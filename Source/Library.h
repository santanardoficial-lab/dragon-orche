#pragma once
// Instrumentos: 0 Violines,1 ViolinSolo,2 Violas,3 Cellos,4 Contrabajo,5 Trompeta,6 Trompa,7 Trombon,
// 8 Tuba,9 Flauta,10 Piccolo,11 Oboe,12 Clarinete,13 Fagot,14 Percusion
inline const char* const instNames[15]={"Violines","ViolinSolo","Violas","Cellos","Contrabajo","Trompeta","Trompa",
 "Trombon","Tuba","Flauta","Piccolo","Oboe","Clarinete","Fagot","Percusion"};
struct Preset { const char* name; int cat; int layer[5]; int art; float atk, rel, cutoff; int rev; float wet, wide; };
inline const char* const catNames[4]={"Strings","Brass","Woodwinds","Cinematic"};
#define X -1
inline const Preset presets[]={
 {"Dragon Ice Strings",0,{0,2,3,4,X},0,120,600,14000,2,.35f,.4f},{"Frozen Violin",0,{1,X,X,X,X},0,60,400,16000,1,.3f,0},
 {"Ice Legato",0,{0,2,X,X,X},0,200,700,12000,1,.35f,.2f},{"Silver Ensemble",0,{0,1,2,3,X},0,90,500,18000,5,.25f,.4f},
 {"Dark Cello",0,{3,X,X,X,X},0,100,600,5000,1,.3f,0},{"Frozen Staccato",0,{0,2,3,X,X},1,1,250,15000,0,.25f,.3f},
 {"Dragon Tremolo",0,{0,2,3,X,X},2,150,600,12000,2,.4f,.5f},{"Epic Strings",0,{0,2,3,4,X},0,80,700,18000,6,.35f,.6f},
 {"Crystal Violin",0,{1,0,X,X,X},0,40,500,20000,4,.3f,.3f},{"Ice Orchestra",0,{0,2,3,4,6},0,150,800,13000,2,.4f,.5f},
 {"Dragon Brass",1,{5,6,7,8,X},0,40,350,16000,2,.3f,.3f},{"Ice Trumpet",1,{5,X,X,X,X},0,20,250,18000,1,.25f,0},
 {"Epic Horns",1,{6,X,X,X,X},0,60,500,14000,6,.35f,.5f},{"Frozen Trombones",1,{7,X,X,X,X},0,40,400,12000,1,.3f,.3f},
 {"Silver Brass Ensemble",1,{5,6,7,X,X},0,30,350,18000,5,.25f,.3f},{"Dark Brass",1,{6,7,8,X,X},0,70,500,4500,2,.35f,.3f},
 {"Dragon Power Brass",1,{5,6,7,8,14},0,10,400,20000,6,.3f,.5f},{"Cinematic Horns",1,{6,7,X,X,X},0,180,800,9000,6,.45f,.5f},
 {"Ice Tuba",1,{8,X,X,X,X},0,30,300,10000,1,.2f,0},{"Brass Attack",1,{5,6,7,8,X},1,1,200,20000,0,.25f,.2f},
 {"Dragon Flute",2,{9,X,X,X,X},0,40,350,18000,1,.3f,0},{"Frozen Oboe",2,{11,X,X,X,X},0,40,350,15000,5,.3f,0},
 {"Crystal Clarinet",2,{12,X,X,X,X},0,30,300,17000,4,.3f,0},{"Ice Piccolo",2,{10,X,X,X,X},0,10,250,20000,1,.3f,0},
 {"Dark Woodwinds",2,{12,13,X,X,X},0,80,500,4000,2,.35f,.2f},{"Silver Winds",2,{9,11,12,X,X},0,50,400,19000,5,.3f,.3f},
 {"Dragon Bassoon",2,{13,X,X,X,X},0,30,300,9000,0,.2f,0},{"Woodwinds Ensemble",2,{9,11,12,13,X},0,50,400,16000,1,.3f,.3f},
 {"Frozen Flute",2,{9,10,X,X,X},0,250,900,11000,3,.5f,.4f},{"Cinematic Winds",2,{9,12,13,X,X},1,1,300,16000,6,.4f,.5f},
 {"Dragon Epic",3,{0,3,6,7,14},0,20,700,18000,6,.35f,.6f},{"Frozen Atmosphere",3,{0,2,9,X,X},2,1200,2500,7000,6,.6f,.8f},
 {"Ice Storm",3,{0,3,4,14,X},2,300,1500,12000,6,.5f,.7f},{"Dark Dragon",3,{3,4,8,13,X},0,400,1500,2800,3,.45f,.4f},
 {"Frozen Impact",3,{14,8,4,X,X},1,1,900,14000,6,.45f,.5f},{"Dragon Rise",3,{0,6,7,8,X},2,2500,1500,16000,6,.4f,.6f},
 {"Silver Trailer",3,{5,6,0,3,14},1,1,500,19000,2,.35f,.6f},{"Ice Battle",3,{14,0,7,X,X},1,1,350,17000,2,.3f,.5f},
 {"Dragon Fantasy",3,{1,9,0,3,X},0,200,1000,15000,3,.4f,.5f},{"Frozen Masterpiece",3,{0,3,6,9,5},0,120,900,18000,2,.4f,.5f}};
#undef X
constexpr int numPresets=(int)(sizeof(presets)/sizeof(presets[0]));
