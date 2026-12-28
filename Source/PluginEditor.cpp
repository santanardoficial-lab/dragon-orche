#include "PluginEditor.h"
#include "BinaryData.h"
using namespace juce;
static const Colour ice(0xff35b6ff), dark(0xf2060a14);

IceLook::IceLook(){ setColour(TextButton::buttonColourId,Colour(0xff111a2b)); setColour(TextButton::buttonOnColourId,Colour(0xff1274d8));
    setColour(ComboBox::backgroundColourId,Colour(0xff0a1120)); setColour(Slider::thumbColourId,Colour(0xffdfe9f5));
    setColour(Slider::trackColourId,ice); setColour(Slider::backgroundColourId,Colour(0xff02050b)); }
void IceLook::drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float a0,float a1,Slider&){
    auto r=Rectangle<int>(x,y,w,h).toFloat().reduced(3); auto c=r.getCentre(); const float rad=r.getWidth()*.5f, a=a0+pos*(a1-a0);
    g.setGradientFill(ColourGradient(Colour(0xfff4f8ff),r.getX(),r.getY(),Colour(0xff4a5568),r.getRight(),r.getBottom(),false));
    g.fillEllipse(r); g.setColour(dark); g.drawEllipse(r,2);
    g.setColour(ice); g.drawLine({c.getPointOnCircumference(rad*.25f,a),c.getPointOnCircumference(rad*.95f,a)},4);
}
Slider& Panel::knob(const String& id,int x,int y,int size,Slider::SliderStyle style){
    auto* s=sliders.add(new Slider(style,Slider::NoTextBox)); addAndMakeVisible(s);
    s->setBounds(Rectangle<int>(size,size).withCentre({x,y})); s->setPopupDisplayEnabled(true,true,this);
    sa.add(new AudioProcessorValueTreeState::SliderAttachment(proc.apvts,id,*s)); return *s;
}
TextButton& Panel::button(const String& text,Rectangle<int> r,const String& param){
    auto* b=buttons.add(new TextButton(text)); addAndMakeVisible(b); b->setBounds(r);
    if(param.isNotEmpty()){ b->setClickingTogglesState(true); ba.add(new AudioProcessorValueTreeState::ButtonAttachment(proc.apvts,param,*b)); }
    return *b;
}
Panel::Panel(Processor& p):proc(p),kb(p.keys,MidiKeyboardComponent::horizontalKeyboard){
    setLookAndFeel(&look); bg=ImageCache::getFromMemory(BinaryData::fondo_png,BinaryData::fondo_pngSize); setSize(1536,1024);
    favs.addLines(Processor::userDir().getChildFile("favoritos.txt").loadFileAsString());
    // Sistema
    const char* sys[4]={"chan","trans","vmin","vmax"};
    for(int i=0;i<4;++i){ auto& s=knob(sys[i],200,318+i*31,30,Slider::IncDecButtons);
        s.setTextBoxStyle(Slider::TextBoxLeft,false,42,26); s.setBounds(128,305+i*31,108,27); }
    art.addItemList({"Sustain","Corta","Tremolo","Pizzicato"},1); addAndMakeVisible(art); art.setBounds(120,429,116,27);
    ca.add(new AudioProcessorValueTreeState::ComboBoxAttachment(proc.apvts,"art",art));
    auto& poly=knob("poly",0,0,30,Slider::LinearBar); poly.setBounds(128,460,108,26);
    // Rendimiento
    button("REINICIAR",{55,537,102,32}).onClick=[this]{ proc.resetRR=1; };
    auto& porta=knob("porta",0,0,30,Slider::LinearBar); porta.setBounds(170,537,103,32); porta.setTextValueSuffix(" ms porta");
    button("LEGATO",{288,537,84,32},"legato"); button("MONO",{386,537,84,32},"mono");
    // Envolvente, reverb, stereo, master
    const char* env[5]={"atk","hold","dec","susl","rel"}; const int ex[5]={85,177,269,360,451};
    for(int i=0;i<5;++i) knob(env[i],ex[i],752,62);
    button("ON",{946,304,42,34},"revon");
    rev.addItemList({"Room","Hall","Concert Hall","Cathedral","Plate","Chamber","Cinematic Space"},1); addAndMakeVisible(rev); rev.setBounds(995,304,166,34);
    ca.add(new AudioProcessorValueTreeState::ComboBoxAttachment(proc.apvts,"rev",rev));
    knob("pre",980,380,56); knob("wet",1062,380,56); knob("dry",1141,380,56);
    button("ON",{1238,285,42,36},"ston"); knob("wide",1261,368,70);
    knob("tune",1427,380,76); knob("cut",1427,455,30,Slider::LinearBar).setBounds(1358,441,138,26);
    auto& co=knob("coarse",0,0,30,Slider::LinearBar); co.setBounds(1353,477,148,28); co.setTextValueSuffix(" semitonos");
    knob("pan",1427,566,58); knob("gain",1384,648,40,Slider::LinearVertical).setBounds(1365,590,38,115);
    button("M",{1464,763,36,28},"mute");
    // Mezclas: 5 capas + volumen general
    const int mx[6]={995,1053,1112,1171,1229,1290};
    for(int i=0;i<6;++i){ const String n(i+1);
        knob(i<5?"lpan"+n:String("pan"),mx[i],534,48);
        knob(i<5?"vol"+n:String("gain"),0,0,30,Slider::LinearVertical).setBounds(mx[i]-18,576,36,150);
        if(i<5){ button("M",{mx[i]-27,752,26,26},"lmute"+n); button("S",{mx[i]+1,752,26,26},"solo"+n); } }
    // Presets (circulo central)
    button("<",{612,474,42,42}).onClick=[this]{ step(-1); };
    button(">",{798,474,42,42}).onClick=[this]{ step(1); };
    button("PRESETS",{670,545,112,36}).onClick=[this]{ browser.setVisible(!browser.isVisible()); browser.toFront(false); refresh(); };
    addChildComponent(browser); browser.setBounds(505,250,440,560);
    cat.addItemList({"Todas","Strings","Brass","Woodwinds","Cinematic","Favoritos","Usuario"},1); cat.setSelectedId(1,dontSendNotification);
    cat.onChange=[this]{ refresh(); }; search.setTextToShowWhenEmpty("Buscar...",Colours::grey); search.onTextChange=[this]{ refresh(); };
    cat.setBounds(0,0,180,30); search.setBounds(185,0,255,30); list.setBounds(0,34,440,450);
    for(Component* c:{(Component*)&cat,(Component*)&search,(Component*)&list}) browser.addAndMakeVisible(c);
    const char* names[5]={"Guardar","Favorito","Eliminar","Restaurar","Carpeta"};
    for(int i=0;i<5;++i){ auto* b=buttons.add(new TextButton(names[i])); browser.addAndMakeVisible(b); b->setBounds(i*88,488,86,34);
        b->onClick=[this,i]{
            auto user=Processor::userDir().getChildFile(proc.presetName()+".dio");
            if(i==1){ const auto n=proc.presetName(); if(favs.contains(n)) favs.removeString(n); else favs.add(n);
                Processor::userDir().getChildFile("favoritos.txt").replaceWithText(favs.joinIntoString("\n")); refresh(); }
            if(i==2 && user.existsAsFile()){ user.moveToTrash(); refresh(); }
            if(i==3){ if(user.existsAsFile()) proc.loadFile(user); else for(int k=0;k<numPresets;++k) if(proc.presetName()==presets[k].name) proc.loadPreset(k); }
            if(i==0||i==4){ const bool save=i==0;
                chooser=std::make_unique<FileChooser>(save?"Guardar preset":"Carpeta de muestras",save?Processor::userDir():proc.samplesDir(),save?"*.dio":"");
                chooser->launchAsync(save?(FileBrowserComponent::saveMode|FileBrowserComponent::canSelectFiles)
                                         :(FileBrowserComponent::openMode|FileBrowserComponent::canSelectDirectories),
                    [this,save](const FileChooser& fc){ auto f=fc.getResult(); if(f==File()) return;
                        if(save) proc.saveFile(Processor::userDir().getChildFile(f.getFileNameWithoutExtension()+".dio")); else proc.setFolder(f);
                        refresh(); }); }
        }; }
    addAndMakeVisible(kb); kb.setBounds(118,868,1320,132); kb.setAvailableRange(12,96); kb.setOctaveForMiddleC(4); kb.setKeyWidth(1320.f/50.f);
    kb.setColour(MidiKeyboardComponent::keyDownOverlayColourId,ice); browser.toFront(false);
    startTimerHz(30);
}
Panel::~Panel(){ setLookAndFeel(nullptr); }
void Panel::refresh(){
    shown.clear(); files=Processor::userDir().findChildFiles(File::findFiles,false,"*.dio");
    const int c=cat.getSelectedId(); const auto q=search.getText();
    for(int i=0;i<numPresets+files.size();++i){
        const String n=i<numPresets?String(presets[i].name):files[i-numPresets].getFileNameWithoutExtension();
        const bool ok=c==1||(c>=2&&c<=5&&i<numPresets&&presets[i].cat==c-2)||(c==6&&favs.contains(n))||(c==7&&i>=numPresets);
        if(ok && (q.isEmpty()||n.containsIgnoreCase(q))) shown.add(i);
    }
    list.updateContent(); list.repaint();
}
void Panel::paintListBoxItem(int row,Graphics& g,int w,int h,bool){
    if(!isPositiveAndBelow(row,shown.size())) return; const int i=shown[row];
    const String n=i<numPresets?String(presets[i].name):files[i-numPresets].getFileNameWithoutExtension();
    if(n==proc.presetName()) g.fillAll(Colour(0xff12508f));
    g.setColour(Colours::white); g.setFont(18.f); g.drawText((favs.contains(n)?"* ":"  ")+n,6,0,w,h,Justification::centredLeft);
}
void Panel::listBoxItemClicked(int row,const MouseEvent&){
    if(!isPositiveAndBelow(row,shown.size())) return; const int i=shown[row];
    if(i<numPresets) proc.loadPreset(i); else proc.loadFile(files[i-numPresets]); list.repaint();
}
void Panel::step(int d){ int i=0; for(int k=0;k<numPresets;++k) if(proc.presetName()==presets[k].name) i=k; proc.loadPreset((i+d+numPresets)%numPresets); }
void Panel::mouseDrag(const MouseEvent& e){
    if(Rectangle<int>(270,272,198,198).contains(e.getMouseDownPosition()))
        proc.set("curve",jlimit(.3f,3.f,1.f+(float)e.getDistanceFromDragStartY()/80.f));
}
void Panel::timerCallback(){
    t+=1.f/30; for(int i=0;i<2;++i) vu[i]=jmax(proc.peak[i].exchange(0),vu[i]*.85f);
    for(int i=0;i<5;++i) lv[i]=jmax(proc.layerPeak[i].exchange(0),lv[i]*.85f);
    repaint();
}
void Panel::paint(Graphics& g){
    g.drawImage(bg,getLocalBounds().toFloat());
    auto box=[&](int x,int y,int w,int h){ g.setColour(dark); g.fillRoundedRectangle((float)x,(float)y,(float)w,(float)h,5); };
    auto text=[&](const String& s,int x,int y,int w,int h,float size=17.f){ g.setColour(Colours::white); g.setFont(size);
        g.drawFittedText(s,x,y,w,h,Justification::centred,2); };
    box(52,429,66,27); text("ARTIC.",52,429,66,27,15); box(52,460,74,27); text("VOCES",52,460,74,27,15);
    box(52,273,184,27); text("MIDI: HOST",52,273,184,27);
    // Curva de velocidad
    box(270,272,198,198); Path c; for(int i=0;i<=40;++i){ const float x=(float)i/40, y=.15f+.85f*std::pow(x,proc.raw("curve"));
        if(i==0) c.startNewSubPath(272,468-y*194); else c.lineTo(272+x*194,468-y*194); }
    g.setColour(ice); g.strokePath(c,PathStrokeType(3));
    // Envolvente real
    box(48,616,432,104); const float a=proc.raw("atk")/5000*90+8, h=proc.raw("hold")/2000*60, d=proc.raw("dec")/5000*90+8,
        s=695-proc.raw("susl")*.7f, r=proc.raw("rel")/8000*90+8;
    Path e; e.startNewSubPath(52,697); e.lineTo(52+a,622); e.lineTo(52+a+h,622); e.lineTo(52+a+h+d,s); e.lineTo(476-r,s); e.lineTo(476,697);
    g.setColour(ice.withAlpha(.5f)); g.fillPath(e); g.setColour(Colours::white); g.strokePath(e,PathStrokeType(2));
    text(String((int)proc.raw("atk"))+" ms   |   "+String((int)proc.raw("hold"))+" ms   |   "+String((int)proc.raw("dec"))+" ms   |   "
         +String((int)proc.raw("susl"))+" %   |   "+String((int)proc.raw("rel"))+" ms",50,699,428,20,15);
    // Controles del dibujo sin funcion: se tapan
    box(1192,285,40,36); box(1286,285,38,36); box(1356,762,36,30); box(1353,732,148,24); text("ESTEREO",1353,732,148,24);
    // Mezclas
    const auto names=StringArray::fromTokens(proc.apvts.state.getProperty("layers").toString(),"|","");
    box(966,572,352,208);
    for(int i=0;i<6;++i){ const int x=i<5?std::array<int,5>{995,1053,1112,1171,1229}[(size_t)i]:1290;
        text(i==5?"MASTER":(i<names.size()?names[i]:String("-")),x-29,728,58,22,13);
        if(i<5){ g.setColour(ice); const float v=jmin(1.f,lv[i]*3); g.fillRect((float)x+19,720-140*v,5.f,140*v); } }
    // Medidores L/R
    box(1440,588,60,118); for(int i=0;i<2;++i){ const float v=jlimit(0.f,1.f,(Decibels::gainToDecibels(vu[i])+60)/60);
        g.setColour(proc.clip.load()&&v>.98f?Colours::red:ice); g.fillRect(1446.f+(float)i*28,703-112*v,20.f,112*v); }
    // Informacion real
    box(66,815,188,30); text(String(proc.load.getLoadAsPercentage(),1)+" %",66,815,188,30);
    box(264,815,184,30); text(String(proc.numSamples.load()),264,815,184,30); box(300,845,120,18); text("MUESTRAS",300,845,120,18,13);
    box(1092,815,174,30); text(String(proc.activeVoices.load()),1092,815,174,30);
    box(1276,815,190,30); text(String((double)proc.ram.load()/1048576.0,0)+" MB",1276,815,190,30);
    // Circulo: fuego y preset
    { Graphics::ScopedSaveState st(g); Path clip; clip.addEllipse(595,364,262,262); g.reduceClipRegion(clip);
      for(int i=0;i<7;++i){ const float x=620+(float)i*35, hh=110+60*std::sin(t*3+(float)i*1.9f), sw=20*std::sin(t*4+(float)i);
        Path f; f.startNewSubPath(x-25,630); f.quadraticTo(x-28,630-hh*.5f,x+sw,630-hh); f.quadraticTo(x+25,630-hh*.4f,x+25,630); f.closeSubPath();
        g.setColour(Colour(0x5066e8ff)); g.fillPath(f); } }
    box(622,420,208,48); text(proc.presetName(),622,420,208,48,22);
    if(proc.ram.load()==0){ box(622,590,208,46); text("Faltan las muestras: PRESETS > Carpeta",622,590,208,46,15); }
    if(browser.isVisible()) box(498,243,454,574);
}
