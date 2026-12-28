#pragma once
#include "PluginProcessor.h"
struct IceLook : juce::LookAndFeel_V4 {
    IceLook();
    void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
};
// Coordenadas de la imagen de fondo (1536 x 1024)
class Panel : public juce::Component, private juce::Timer, private juce::ListBoxModel {
public:
    explicit Panel(Processor&);
    ~Panel() override;
    void paint(juce::Graphics&) override;
    void mouseDrag(const juce::MouseEvent&) override;
private:
    void timerCallback() override;
    int getNumRows() override { return shown.size(); }
    void paintListBoxItem(int,juce::Graphics&,int,int,bool) override;
    void listBoxItemClicked(int,const juce::MouseEvent&) override;
    void refresh();
    void step(int);
    juce::Slider& knob(const juce::String&,int,int,int,juce::Slider::SliderStyle=juce::Slider::RotaryHorizontalVerticalDrag);
    juce::TextButton& button(const juce::String&,juce::Rectangle<int>,const juce::String& param={});
    Processor& proc; IceLook look; juce::Image bg;
    juce::OwnedArray<juce::Slider> sliders; juce::OwnedArray<juce::TextButton> buttons;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> sa;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::ButtonAttachment> ba;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ca;
    juce::ComboBox art, rev, cat; juce::TextEditor search; juce::ListBox list{"",this}; juce::Component browser;
    juce::MidiKeyboardComponent kb;
    juce::Array<int> shown; juce::Array<juce::File> files; juce::StringArray favs;
    std::unique_ptr<juce::FileChooser> chooser;
    float t=0, vu[2]{}, lv[5]{};
};
class Editor : public juce::AudioProcessorEditor {
public:
    explicit Editor(Processor& p):AudioProcessorEditor(p),panel(p){ addAndMakeVisible(panel); setResizable(true,true);
        setResizeLimits(768,512,1536,1024); getConstrainer()->setFixedAspectRatio(1.5); setSize(1152,768); }
    void resized() override { panel.setTransform(juce::AffineTransform::scale((float)getWidth()/1536.f)); }
private:
    Panel panel;
};
