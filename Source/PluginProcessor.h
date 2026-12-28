#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <map>
#include "Library.h"

struct Zone { juce::AudioBuffer<float> data; double rate; int root, vel, rr; };
struct Instrument { std::vector<std::unique_ptr<Zone>> art[4]; int maxVel[4]={1,1,1,1}; size_t bytes=0; bool loops=true; };
struct Voice {
    const Zone* z=nullptr; double pos=0, step=1; int note=-1, layer=0, stage=0, count=0;
    float env=0, gain=0, glide=0, glideStep=0, relFrom=0; bool held=false, loop=false; juce::uint32 age=0;
};

class Processor : public juce::AudioProcessor {
public:
    Processor();
    void prepareToPlay(double,int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Dragon Ice Orchestral"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;

    void loadPreset(int);
    void loadLayers();
    bool saveFile(const juce::File&);
    bool loadFile(const juce::File&);
    void setFolder(const juce::File&);
    static juce::File userDir();
    juce::File samplesDir() const;
    juce::String presetName() const { return apvts.state.getProperty("preset", presets[0].name).toString(); }
    float raw(const juce::String& id) const { return apvts.getRawParameterValue(id)->load(); }
    void set(const juce::String& id, float v);

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keys;
    juce::AudioProcessLoadMeasurer load;
    std::atomic<int> activeVoices{0}, numSamples{0}, resetRR{0};
    std::atomic<size_t> ram{0};
    std::atomic<float> peak[2]{}, layerPeak[5]{};
    std::atomic<bool> clip{false};
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    std::shared_ptr<Instrument> read(const juce::String&);
    void noteOn(int,float);
    void noteOff(int);
    void start(int,float,int glideFrom);
    void render(juce::AudioBuffer<float>&,int,int);

    std::array<std::shared_ptr<Instrument>,5> layers;
    std::map<juce::String,std::shared_ptr<Instrument>> cache;
    juce::SpinLock lock;
    std::array<Voice,64> voices;
    std::vector<std::pair<int,float>> stack;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::Reverb reverb;
    juce::dsp::DelayLine<float> preDelay{96000}, dbl{4096};
    juce::AudioBuffer<float> wetBuf;
    double sr=44100, lfo=0;
    float bend=0, mod=0, expr=1, touch=0;
    bool pedal=false;
    int rrCount=0; juce::uint32 clockAge=0;
};
