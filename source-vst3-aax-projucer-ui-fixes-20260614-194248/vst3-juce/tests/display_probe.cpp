// Independent VST3 host fixture. No DB-5035 processor code or editor linked.
#include "../Source/ReadDisplayVST3.h"
#include <pluginterfaces/base/ipluginbase.h>
#include <pluginterfaces/vst/ivstaudioprocessor.h>
#include <pluginterfaces/vst/ivstprocesscontext.h>
#include <pluginterfaces/vst/ivstparameterchanges.h>
#include <pluginterfaces/vst/ivsteditcontroller.h>
#include <pluginterfaces/vst/ivstmessage.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>
#include <string>
#include <stdexcept>
#include <chrono>
#include <ctime>
#include <thread>
#include <vector>
#include <iomanip>
#if defined(_WIN32)
 #define NOMINMAX
 #include <windows.h>
 #include <psapi.h>
#else
 #include <CoreFoundation/CoreFoundation.h>
 #include <mach/mach.h>
#endif
using namespace Steinberg;
using namespace Steinberg::Vst;
using qingaudio::display::IReadDisplayV1;
using qingaudio::display::State;
using qingaudio::display::Frame;
using qingaudio::display::iidV1;
using Clock = std::chrono::steady_clock;
void check(bool ok, const char* why) { if (!ok) throw std::runtime_error(why); }
static void pump(int ms) {
    const auto until=Clock::now()+std::chrono::milliseconds(ms);
    do {
     #if defined(_WIN32)
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
        Sleep(1);
     #else
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.005,false);
     #endif
    } while (Clock::now()<until);
}
static uint64_t rss() {
 #if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS p{};
    check(GetProcessMemoryInfo(GetCurrentProcess(),&p,sizeof p),"memory");
    return p.WorkingSetSize;
 #else
    mach_task_basic_info_data_t m{};
    mach_msg_type_number_t n=MACH_TASK_BASIC_INFO_COUNT;
    check(task_info(mach_task_self(),MACH_TASK_BASIC_INFO,(task_info_t)&m,&n)==KERN_SUCCESS,"memory");
    return m.resident_size;
 #endif
}
struct Queue final:IParameterChanges,IParamValueQueue {
    ParamID id=0;
    double requested=0;
    tresult PLUGIN_API queryInterface(const TUID,void** p)override{*p=nullptr;return kNoInterface;}
    uint32 PLUGIN_API addRef()override{return 1;}
    uint32 PLUGIN_API release()override{return 1;}
    ParamID PLUGIN_API getParameterId()override{return id;}
    int32 PLUGIN_API getPointCount()override{return 1;}
    tresult PLUGIN_API getPoint(int32 i,int32& at,ParamValue& v)override{v=requested;at=0;return i? kResultFalse:kResultOk;}
    tresult PLUGIN_API addPoint(int32,ParamValue,int32&)override{return kNotImplemented;}
    int32 PLUGIN_API getParameterCount()override{return 1;}
    IParamValueQueue* PLUGIN_API getParameterData(int32 i)override{return i?nullptr:this;}
    IParamValueQueue* PLUGIN_API addParameterData(const ParamID&,int32&)override{return nullptr;}
};
struct Module {
    IPluginFactory* factory{};
    PClassInfo info{};
 #if defined(_WIN32)
    HMODULE handle{};
    void* sym(const char* n){return reinterpret_cast<void*>(GetProcAddress(handle,n));}
 #else
    CFBundleRef handle{};
    void* sym(const char* n){
        auto s=CFStringCreateWithCString(nullptr,n,kCFStringEncodingUTF8);
        auto* p=CFBundleGetFunctionPointerForName(handle,s);
        CFRelease(s);return p;
    }
 #endif
    explicit Module(const char* path){
     #if defined(_WIN32)
        handle=LoadLibraryA(path);
        check(handle && sym("InitDll") && reinterpret_cast<bool(*)()>(sym("InitDll"))(),"Windows module");
     #else
        auto url=CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8*)path,std::strlen(path),true);
        handle=CFBundleCreate(nullptr,url);CFRelease(url);
        check(handle && CFBundleLoadExecutable(handle) && sym("bundleEntry")
              && reinterpret_cast<bool(*)(CFBundleRef)>(sym("bundleEntry"))(handle),"Mac bundle");
     #endif
        auto get=reinterpret_cast<IPluginFactory*(PLUGIN_API*)()>(sym("GetPluginFactory"));
        check(get && (factory=get()) && factory->getClassInfo(0,&info)==kResultOk,"factory");
        check(std::string(info.name)=="DB-5035 Qing Compressor","unexpected plug-in");
    }
    ~Module(){
        factory->release();
     #if defined(_WIN32)
        reinterpret_cast<bool(*)()>(sym("ExitDll"))(); FreeLibrary(handle);
     #else
        reinterpret_cast<bool(*)()>(sym("bundleExit"))(); CFRelease(handle);
     #endif
    }
};
struct Unit {
    IComponent* c{};
    IAudioProcessor* dsp{};
    IEditController* ctl{};
    IConnectionPoint *a{},*b{};
    Queue queue;
    ProcessContext context{};
    ProcessData d{};
    AudioBusBuffers buses[2]{};
    float left[256]{},right[256]{};
    float* channels[2]{left,right};
    int pos{};
    explicit Unit(Module& m){
        m.factory->createInstance(m.info.cid,IComponent_iid,(void**)&c);
        check(c && c->initialize(nullptr)==kResultOk,"init");
        c->queryInterface(IAudioProcessor_iid,(void**)&dsp);
        check(dsp!=nullptr,"IAudioProcessor");
        TUID cid{};
        check(c->getControllerClassId(cid)==kResultOk,"controller class");
        m.factory->createInstance(cid,IEditController_iid,(void**)&ctl);
        check(ctl && ctl->initialize(nullptr)==kResultOk,"controller");
        c->queryInterface(IConnectionPoint_iid,(void**)&a);
        ctl->queryInterface(IConnectionPoint_iid,(void**)&b);
        check(a && b,"connection");
        a->connect(b); b->connect(a);
        for(int i=0;i<ctl->getParameterCount();++i){
            ParameterInfo p{};
            ctl->getParameterInfo(i,p);
            if(std::u16string(p.title)==u"Agent Read") queue.id=p.id;
        }
        check(queue.id!=0,"Agent Read parameter");
        const auto n=c->getBusCount(kAudio,kInput);
        SpeakerArrangement stereo[]{SpeakerArr::kStereo,SpeakerArr::kStereo};
        check(n>0 && n<=2 && dsp->setBusArrangements(stereo,n,stereo,1)==kResultOk,"stereo");
        c->activateBus(kAudio,kInput,0,true);
        if(n==2)c->activateBus(kAudio,kInput,1,false);
        c->activateBus(kAudio,kOutput,0,true);
        ProcessSetup setup{kRealtime,kSample32,256,48000};
        check(dsp->setupProcessing(setup)==kResultOk && c->setActive(true)==kResultOk,"active");
        dsp->setProcessing(true);
        buses[0].numChannels=2;buses[0].channelBuffers32=channels;
        context.sampleRate=48000; context.state=ProcessContext::kPlaying;
        d.numInputs=n; d.numOutputs=1; d.numSamples=256;
        d.inputs=d.outputs=buses; d.processContext=&context;
    }
    void run(int action=-1){
        for(int i=0;i<256;++i){
            left[i]=(float)((pos+i)%1024-512)/1024;
            right[i]=(float)((pos+i)%687-343)/1024;
        }
        context.projectTimeSamples=pos;
        buses[0].silenceFlags=0;
        queue.requested=action;
        d.inputParameterChanges=action<0 ? nullptr : &queue;
        check(dsp->process(d)==kResultOk,"process");
        pos+=256;
    }
    IReadDisplayV1* query(){
        void* ptr=nullptr;
        return c->queryInterface(iidV1,&ptr)==kResultOk ? static_cast<IReadDisplayV1*>(ptr) : nullptr;
    }
    ~Unit(){
        dsp->setProcessing(false); c->setActive(false);
        b->disconnect(a); a->disconnect(b); b->release(); a->release();
        ctl->terminate(); ctl->release(); dsp->release(); c->terminate(); c->release();
    }
};
static Frame snapshot(IReadDisplayV1* p){
    Frame f{};
    check(p && p->readDisplay(&f,sizeof f)==0 && f.size==3192,"Frame size");
    return f;
}
int main(int argc,char** argv){
 try{
    check(argc==3,"display_probe module old|new|live");
    Module m(argv[1]);
    const std::string mode=argv[2];
    if(mode=="live"){
        IReadDisplayV1* provider{};
        {
            Unit a(m), other(m);
            provider=a.query();
            auto* wrong=other.query();
            check(provider && wrong && provider!=wrong,"instance identity");
            check(snapshot(provider).state==State::unavailable,"unauthorised");
            a.run(1);pump(1250);
            std::cout<<"ready"<<std::endl;
            std::string cmd;
            while(std::cin>>cmd && cmd!="quit"){
                if(cmd=="on" || cmd=="off"){a.run(cmd=="on"?1:0);pump(1200);}
                if(cmd=="feed")for(int i=0;i<150;++i)a.run();
                if(cmd=="read"){
                    auto* q=a.query();
                    auto f=snapshot(q);
                    q->release();
                    check(snapshot(wrong).count==0 && !snapshot(wrong).generation,"wrong instance");
                    std::cout<<"frame "<<int(f.state)<<' '<<f.count<<' '<<f.generation<<' '<<f.revision<<' '
                             <<f.firstSample<<' '<<f.sampleStep<<' '<<f.sampleRate<<' '<<f.curves;
                    for(unsigned c=0;c<f.curves;++c){
                        const auto& v=f.data[c];
                        std::cout<<' '<<int(v.signal)<<' '<<int(v.unit)<<' '<<v.channel;
                        for(unsigned i=0;i<f.count;++i)std::cout<<' '<<std::setprecision(9)<<v.value[i];
                    }
                    std::cout<<std::endl;
                }else std::cout<<"done"<<std::endl;
            }
            wrong->release();
        }
        check(snapshot(provider).state==State::unavailable,"detached");
        provider->release();
        std::cout<<"detached"<<std::endl;
        return 0;
    }
    const auto rss0=rss();
    Unit a(m),b(m),c(m),d(m);
    Unit* units[]{&a,&b,&c,&d};
    for(auto* p:units)for(int i=0;i<120;++i)p->run();
    const auto rss1=rss();
    uint64_t bits=1469598103934665603ull;
    for(int i=0;i<250;++i){
        a.run();
        for(auto* channel:a.channels)for(int j=0;j<256;++j){
            uint32_t raw{};
            std::memcpy(&raw,&channel[j],4);
            bits=(bits^raw)*1099511628211ull;
        }
    }
    std::cout<<"audio "<<bits<<" latency "<<a.dsp->getLatencySamples()<<" rss "<<rss0<<' '<<rss1<<std::endl;
    for(int n:{1,4}){
        auto start=Clock::now();auto cpu=std::clock();
        for(int i=0;i<3200;++i)units[i%n]->run();
        std::cout<<"timing "<<n<<' '<<std::chrono::duration<double>(Clock::now()-start).count()
                 <<' '<<double(std::clock()-cpu)/CLOCKS_PER_SEC<<' '<<rss()<<std::endl;
    }
    auto* q=a.query();
    check((q!=nullptr)==(mode=="new"),"old/new discovery");
    if(q)q->release();
    return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}
}
