#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;

AudioProcessorValueTreeState::ParameterLayout Processor::layout() {
    AudioProcessorValueTreeState::ParameterLayout l;
    auto f=[&](const String& id,const String& n,float a,float b,float d,float step=0.f,float skew=1.f){
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{id,1},n,NormalisableRange<float>(a,b,step,skew),d)); };
    auto c=[&](const String& id,const String& n,StringArray s,int d){ l.add(std::make_unique<AudioParameterChoice>(ParameterID{id,1},n,s,d)); };
    auto t=[&](const String& id,const String& n,bool d){ l.add(std::make_unique<AudioParameterBool>(ParameterID{id,1},n,d)); };
    c("art","Articulacion",{"Sustain","Corta","Tremolo","Pizzicato"},0);
    f("atk","Ataque ms",1,5000,120,0,.35f); f("hold","Mantener ms",0,2000,0); f("dec","Decay ms",1,5000,750,0,.4f);
    f("susl","Sostener %",0,100,100); f("rel","Liberacion ms",10,8000,600,0,.35f);
    f("cut","Filtro Hz",200,20000,14000,0,.35f); f("curve","Curva de velocidad",.3f,3,1);
    f("vmin","Vel. minima",1,127,1,1); f("vmax","Vel. maxima",1,127,127,1);
    f("trans","Transposicion",-24,24,0,1); f("chan","Canal MIDI (0=Omni)",0,16,0,1);
    f("porta","Portamento ms",0,500,0); t("legato","Legato",false); t("mono","Mono",false);
    f("poly","Limite de voces",1,64,48,1); f("tune","Afinacion cents",-100,100,0); f("coarse","Coarse",-24,24,0,1);
    t("revon","Reverb",true); c("rev","Tipo de reverb",{"Room","Hall","Concert Hall","Cathedral","Plate","Chamber","Cinematic Space"},2);
    f("pre","Pre-delay ms",0,200,20); f("wet","Reverb volumen",0,1,.35f); f("dry","Dry",0,1,1);
    t("ston","Stereo doble",true); f("wide","Stereo ajuste",0,1,.4f);
    f("pan","Pan master",-1,1,0); f("gain","Gain dB",-48,12,-6); t("mute","Mute",false);
    for(int i=1;i<=5;++i){ String n(i); f("vol"+n,"Capa "+n+" volumen",0,1.5f,1); f("lpan"+n,"Capa "+n+" pan",-1,1,0);
        t("lmute"+n,"Capa "+n+" mute",false); t("solo"+n,"Capa "+n+" solo",false); }
    return l;
}
Processor::Processor():AudioProcessor(BusesProperties().withOutput("Salida",AudioChannelSet::stereo(),true)),
    apvts(*this,nullptr,"DIO",layout()) { stack.reserve(128); loadPreset(0); }

File Processor::userDir(){ auto d=File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Dragon Audio/Ice Orchestral"); d.createDirectory(); return d; }
File Processor::samplesDir() const {
    auto cfg=userDir().getChildFile("carpeta.txt");
    if(cfg.existsAsFile()){ File f(cfg.loadFileAsString().trim()); if(f.isDirectory()) return f; }
    return File::getSpecialLocation(File::commonApplicationDataDirectory).getChildFile("Dragon Audio/Ice Orchestral/Samples");
}
void Processor::setFolder(const File& f){ userDir().getChildFile("carpeta.txt").replaceWithText(f.getFullPathName()); cache.clear(); loadLayers(); }

std::shared_ptr<Instrument> Processor::read(const String& name) {
    auto it=cache.find(name); if(it!=cache.end()) return it->second;
    auto ins=std::make_shared<Instrument>(); ins->loops=name!="Percusion"; WavAudioFormat wav;
    const char* dirs[4]={"sus","cor","tre","piz"};
    for(int a=0;a<4;++a) for(auto& file: samplesDir().getChildFile(name).getChildFile(dirs[a]).findChildFiles(File::findFiles,false,"*.wav")){
        auto p=StringArray::fromTokens(file.getFileNameWithoutExtension(),"_",""); if(p.size()<3) continue;
        std::unique_ptr<AudioFormatReader> r(wav.createReaderFor(file.createInputStream().release(),true)); if(!r) continue;
        const int len=(int)jmin((int64)r->lengthInSamples,(int64)(r->sampleRate*8)); if(len<64) continue;
        auto z=std::make_unique<Zone>(); z->data.setSize(2,len); r->read(&z->data,0,len,0,true,true);
        z->rate=r->sampleRate; z->root=p[0].getIntValue(); z->vel=p[1].getIntValue(); z->rr=p[2].getIntValue();
        ins->maxVel[a]=jmax(ins->maxVel[a],z->vel); ins->bytes+=(size_t)len*2*sizeof(float);
        ins->art[a].push_back(std::move(z));
    }
    if(!ins->art[0].empty()) cache[name]=ins;
    return ins;
}
void Processor::loadLayers() {
    auto names=StringArray::fromTokens(apvts.state.getProperty("layers").toString(),"|","");
    std::array<std::shared_ptr<Instrument>,5> next; size_t bytes=0; int count=0;
    for(int i=0;i<jmin(5,names.size());++i){ next[(size_t)i]=read(names[i]);
        bytes+=next[(size_t)i]->bytes; for(auto& a:next[(size_t)i]->art) count+=(int)a.size(); }
    { const SpinLock::ScopedLockType sl(lock); for(auto& v:voices) v.z=nullptr; stack.clear(); layers.swap(next); }
    for(auto it=cache.begin();it!=cache.end();) it = names.contains(it->first) ? std::next(it) : cache.erase(it);
    ram=bytes; numSamples=count;
}
void Processor::set(const String& id,float v){ auto* p=apvts.getParameter(id); p->setValueNotifyingHost(p->convertTo0to1(v)); }
void Processor::loadPreset(int i) {
    const auto& p=presets[jlimit(0,numPresets-1,i)]; StringArray names;
    for(int k:p.layer) if(k>=0) names.add(instNames[k]);
    set("art",(float)p.art); set("atk",p.atk); set("rel",p.rel); set("cut",p.cutoff); set("rev",(float)p.rev);
    set("wet",p.wet); set("wide",p.wide); set("hold",0); set("susl",100);
    for(int k=1;k<=5;++k){ String n(k); set("vol"+n,1); set("lpan"+n,0); set("lmute"+n,0); set("solo"+n,0); }
    apvts.state.setProperty("preset",p.name,nullptr); apvts.state.setProperty("layers",names.joinIntoString("|"),nullptr);
    loadLayers();
}
bool Processor::saveFile(const File& f){ apvts.state.setProperty("preset",f.getFileNameWithoutExtension(),nullptr);
    auto x=apvts.copyState().createXml(); return x && x->writeTo(f); }
bool Processor::loadFile(const File& f){ auto x=parseXML(f); if(!x||!x->hasTagName("DIO")) return false;
    apvts.replaceState(ValueTree::fromXml(*x)); loadLayers(); return true; }
void Processor::getStateInformation(MemoryBlock& m){ if(auto x=apvts.copyState().createXml()) copyXmlToBinary(*x,m); }
void Processor::setStateInformation(const void* d,int n){ if(auto x=getXmlFromBinary(d,n)) if(x->hasTagName("DIO")){ apvts.replaceState(ValueTree::fromXml(*x)); loadLayers(); } }

void Processor::prepareToPlay(double rate,int block){
    sr=rate; load.reset(rate,block); dsp::ProcessSpec s{rate,(uint32)block,2};
    filter.prepare(s); filter.reset(); preDelay.prepare(s); dbl.prepare(s); reverb.setSampleRate(rate); reverb.reset();
    preDelay.setMaximumDelayInSamples((int)(rate*.21)+1); wetBuf.setSize(2,block);
    keys.reset(); for(auto& v:voices) v.z=nullptr; stack.clear();
}

void Processor::start(int note,float vel,int glideFrom){
    const int wanted=(int)raw("art"), limit=(int)raw("poly"); const float porta=raw("porta")/1000.f;
    ++rrCount;
    for(int l=0;l<5;++l){
        auto* ins=layers[(size_t)l].get(); if(!ins) continue;
        const int a=ins->art[wanted].empty()?0:wanted;
        const int target=1+roundToInt(vel*(float)(ins->maxVel[a]-1));
        const Zone* best=nullptr; int score=1<<30, matches=0;
        for(auto& z:ins->art[a]){ const int sc=std::abs(z->root-note)*100+std::abs(z->vel-target)*10;
            if(sc<score){score=sc;matches=0;} if(sc==score && (matches++ == 0 || z->rr==1+rrCount%2)) best=z.get(); }
        if(!best || std::abs(best->root-note)>9) continue;          // fuera del rango del instrumento
        Voice* v=nullptr; int used=0;
        for(auto& x:voices){ if(x.z) ++used; else if(!v) v=&x; }
        if(used>=limit || !v){ v=nullptr; for(auto& x:voices) if(x.z && (!v||x.age<v->age)) v=&x; }
        if(!v) return;
        *v=Voice(); v->z=best; v->note=note; v->layer=l; v->held=true; v->age=++clockAge;
        v->gain=0.15f+0.85f*std::pow(vel,raw("curve"));
        v->loop=(a==0||a==2) && ins->loops && best->data.getNumSamples()>(int)best->rate*2;
        v->step=std::pow(2.0,(note-best->root)/12.0)*best->rate/sr;
        if(glideFrom>=0 && porta>0){ v->glide=(float)(glideFrom-note); v->glideStep=v->glide/(porta*(float)sr); }
        if(glideFrom>=0 && a==0 && raw("legato")>.5f) v->pos=jmin(best->rate*.12,best->data.getNumSamples()*.2); // salta el ataque
    }
}
void Processor::noteOn(int note,float velocity){
    if(note>=12 && note<=15){ set("art",(float)(note-12)); return; }        // keyswitch C0..D#0
    note+=(int)raw("trans");
    const float vel=jlimit(raw("vmin"),jmax(raw("vmin"),raw("vmax")),velocity*127.f)/127.f;
    const bool mono=raw("mono")>.5f, legato=raw("legato")>.5f;
    int from=-1;
    if((mono||legato) && !stack.empty()){ from=stack.back().first;
        for(auto& v:voices) if(v.z && v.note==from && v.stage<4){ v.stage=4; v.count=0; v.relFrom=v.env; v.held=false; } }
    if(stack.size()<128) stack.push_back({note,vel});
    start(note,vel,from);
}
void Processor::noteOff(int note){
    if(note>=12 && note<=15) return;
    note+=(int)raw("trans");
    const bool top=!stack.empty() && stack.back().first==note;
    for(size_t i=stack.size();i-->0;) if(stack[i].first==note) stack.erase(stack.begin()+(long)i);
    for(auto& v:voices) if(v.note==note) v.held=false;
    if(top && raw("mono")>.5f && !stack.empty()) start(stack.back().first,stack.back().second,note);
}
void Processor::render(AudioBuffer<float>& out,int from,int n){
    if(n<=0) return;
    const float atk=raw("atk")*.001f*(float)sr, hold=raw("hold")*.001f*(float)sr, dec=raw("dec")*.001f*(float)sr,
        sl=raw("susl")*.01f, rel=raw("rel")*.001f*(float)sr, pitch=raw("coarse")+raw("tune")*.01f+bend*2.f;
    bool anySolo=false; for(int i=1;i<=5;++i) anySolo|=raw("solo"+String(i))>.5f;
    float gl[5],gr[5];
    for(int i=0;i<5;++i){ String k(i+1); const bool on=raw("lmute"+k)<.5f && (!anySolo||raw("solo"+k)>.5f);
        const float g=on?raw("vol"+k):0.f, p=raw("lpan"+k); gl[i]=g*jmin(1.f,1.f-p); gr[i]=g*jmin(1.f,1.f+p); }
    const float depth=jmin(1.f,mod+touch)*.35f; const double lfo0=lfo;
    for(auto& v:voices){
        if(!v.z) continue;
        const auto& d=v.z->data; const int len=d.getNumSamples();
        const double a=len*.35, b=len*.8, x=len*.12;
        const float* sL=d.getReadPointer(0); const float* sR=d.getReadPointer(1);
        double ph=lfo0; float pk=0;
        for(int i=from;i<from+n;++i){
            if(!v.held && !pedal && v.stage<4){ v.stage=4; v.count=0; v.relFrom=v.env; }
            if(v.stage==0){ v.env+=1.f/jmax(1.f,atk); if(v.env>=1){v.env=1;v.stage=1;v.count=0;} }
            else if(v.stage==1){ if(++v.count>=hold){v.stage=2;} }
            else if(v.stage==2){ v.env-=(1-sl)/jmax(1.f,dec); if(v.env<=sl){v.env=sl;v.stage=3;} }
            else if(v.stage==4){ v.env-=v.relFrom/jmax(1.f,rel); if(v.env<=0){v.z=nullptr;break;} }
            if(v.loop && v.pos>=b) v.pos-=b-a;
            const int p=(int)v.pos; if(p>=len-1){v.z=nullptr;break;}
            const float fr=(float)(v.pos-p);
            float L=sL[p]+fr*(sL[p+1]-sL[p]), R=sR[p]+fr*(sR[p+1]-sR[p]);
            if(v.loop && v.pos>b-x){                       // fundido cruzado del bucle
                const float m=(float)((v.pos-(b-x))/x); const int q=jlimit(0,len-1,(int)(v.pos-(b-a)));
                L+=m*(sL[q]-L); R+=m*(sR[q]-R); }
            const float g=v.env*v.gain*expr; L*=g*gl[v.layer]; R*=g*gr[v.layer];
            out.addSample(0,i,L); out.addSample(1,i,R); pk=jmax(pk,std::abs(L),std::abs(R));
            if(std::abs(v.glide)>std::abs(v.glideStep)) v.glide-=v.glideStep; else v.glide=0;
            ph+=5.5/sr; const float semis=pitch+v.glide+depth*(float)std::sin(MathConstants<double>::twoPi*ph);
            v.pos+=v.step*(semis==0?1.0:std::exp2(semis/12.0));
        }
        layerPeak[v.layer]=jmax(layerPeak[v.layer].load(),pk);
    }
    lfo=std::fmod(lfo0+5.5*n/sr,1.0);
}
void Processor::processBlock(AudioBuffer<float>& buf,MidiBuffer& midi){
    ScopedNoDenormals nd; AudioProcessLoadMeasurer::ScopedTimer timer(load,buf.getNumSamples());
    const int n=buf.getNumSamples(); buf.clear();
    keys.processNextMidiBuffer(midi,0,n,true);
    const SpinLock::ScopedTryLockType sl(lock); if(!sl.isLocked()) return;
    if(resetRR.exchange(0)){ rrCount=0; for(auto& v:voices) v.z=nullptr; stack.clear(); pedal=false; }
    const int chan=(int)raw("chan"); int done=0;
    for(const auto meta:midi){
        const auto m=meta.getMessage(); const int at=jlimit(done,n,meta.samplePosition);
        render(buf,done,at-done); done=at;
        if(chan>0 && m.getChannel()!=chan) continue;
        if(m.isNoteOn()) noteOn(m.getNoteNumber(),m.getFloatVelocity());
        else if(m.isNoteOff()) noteOff(m.getNoteNumber());
        else if(m.isPitchWheel()) bend=(float)(m.getPitchWheelValue()-8192)/8192.f;
        else if(m.isChannelPressure()) touch=(float)m.getChannelPressureValue()/127.f;
        else if(m.isController()){ const int c=m.getControllerNumber(); const float val=(float)m.getControllerValue()/127.f;
            if(c==1) mod=val; if(c==11) expr=val; if(c==64) pedal=val>=.5f; }
        else if(m.isAllNotesOff()||m.isAllSoundOff()){ for(auto& v:voices) v.z=nullptr; stack.clear(); }
    }
    render(buf,done,n-done);
    int count=0; for(auto& v:voices) if(v.z) ++count; activeVoices=count;
    filter.setCutoffFrequency(jmin(raw("cut"),(float)sr*.45f));
    dsp::AudioBlock<float> block(buf); filter.process(dsp::ProcessContextReplacing<float>(block));
    if(raw("revon")>.5f){
        const float size[7]={.3f,.65f,.78f,.9f,.55f,.45f,.97f}, damp[7]={.6f,.45f,.4f,.3f,.15f,.5f,.25f};
        const int t=(int)raw("rev"); Reverb::Parameters rp; rp.roomSize=size[t]; rp.damping=damp[t];
        rp.wetLevel=1; rp.dryLevel=0; rp.width=1; reverb.setParameters(rp);
        preDelay.setDelay(raw("pre")*.001f*(float)sr);
        wetBuf.setSize(2,n,false,false,true);
        for(int c=0;c<2;++c) for(int i=0;i<n;++i){ preDelay.pushSample(c,buf.getSample(c,i)); wetBuf.setSample(c,i,preDelay.popSample(c)); }
        reverb.processStereo(wetBuf.getWritePointer(0),wetBuf.getWritePointer(1),n);
        buf.applyGain(raw("dry")); for(int c=0;c<2;++c) buf.addFrom(c,0,wetBuf,c,0,n,raw("wet")*.5f);
    }
    const float wide=raw("ston")>.5f?raw("wide")*.6f:0.f, pan=raw("pan"),
        g=raw("mute")>.5f?0.f:Decibels::decibelsToGain(raw("gain"));
    dbl.setDelay((float)sr*.012f);
    for(int i=0;i<n;++i){
        float L=buf.getSample(0,i), R=buf.getSample(1,i);
        dbl.pushSample(0,.5f*(L+R)); const float d=dbl.popSample(0)*wide;   // se cancela en mono
        L=(L+d)*g*jmin(1.f,1.f-pan); R=(R-d)*g*jmin(1.f,1.f+pan);
        if(std::abs(L)>1||std::abs(R)>1) clip=true;
        L=jlimit(-1.f,1.f,L); R=jlimit(-1.f,1.f,R); buf.setSample(0,i,L); buf.setSample(1,i,R);
        peak[0]=jmax(peak[0].load(),std::abs(L)); peak[1]=jmax(peak[1].load(),std::abs(R));
    }
}
AudioProcessorEditor* Processor::createEditor(){ return new Editor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new Processor(); }
