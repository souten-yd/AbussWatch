#include <Arduino.h>
#include <M5Unified.h>
#include <Preferences.h>
#include "game.hpp"
using namespace abyss;
static Game game;
static M5Canvas canvas(&M5.Display);
static Preferences prefs;
static bool bufferOK=false,imuReady=false,sound=true;
static uint32_t best=0,lastTick=0,lastFrame=0,lastAudio=0,frameCount=0,statAt=0;
static float baseX=0,baseY=0,filteredX=0,filteredY=0;
static int W=466,H=466,beat=0;
static const uint16_t BG=0x0862,GOLD=0xD58A,WHITE16=0xFFFF,PURPLE=0xB49F,RED=0xF166,GREEN=0x8EE3;
static int X(float x){return int(W/2+x*W/233.f);}
static int Y(float y){return int(H/2+y*H/233.f);}
static int S(float r){return std::max(1,int(r*W/233.f));}
static void circle(Vec p,float r,uint16_t c){canvas.fillCircle(X(p.x),Y(p.y),S(r),c);}
static void ring(Vec p,float r,uint16_t c){canvas.drawCircle(X(p.x),Y(p.y),S(r),c);}
static void line(Vec a,Vec b,uint16_t c){canvas.drawLine(X(a.x),Y(a.y),X(b.x),Y(b.y),c);}
static void textAt(const char* s,int y,uint16_t color=WHITE16,int size=2){canvas.setTextDatum(middle_center);canvas.setTextColor(color);canvas.setTextSize(size);canvas.drawString(s,W/2,Y(y));}
static void panel(const char* title,const char* desc,int y){int x=X(-76),yy=Y(y-13),w=S(152),h=S(26);canvas.fillRoundRect(x,yy,w,h,S(5),0x18A6);canvas.drawRoundRect(x,yy,w,h,S(5),GOLD);textAt(title,y-4,GOLD,2);textAt(desc,y+6,WHITE16,1);}
static void calibrate(){imuReady=false;filteredX=filteredY=0;if(M5.Imu.update()){auto d=M5.Imu.getImuData();baseX=d.accel.x;baseY=d.accel.y;imuReady=true;}game.setTilt({});}
static void start(Mode mode){game.begin(mode,esp_random());if(mode==Mode::Tilt)calibrate();beat=0;}
static void input(){
 M5.update();
 auto t=M5.Touch.getDetail();
 bool tap=t.wasPressed();
 float x=(t.x-W/2)*233.f/W,y=(t.y-H/2)*233.f/H;
 if(game.state==State::Menu&&tap){
  if(y>=-25&&y<=3)start(Mode::Touch);
  else if(y>=8&&y<=36)start(Mode::Tilt);
  else if(y>=48&&y<=74)sound=!sound;
  return;
 }
 if(game.state==State::Upgrade&&tap){for(int i=0;i<3;i++)if(std::abs(y-(-39+i*34))<=13&&std::abs(x)<=76){game.choose(i);if(game.mode==Mode::Tilt)calibrate();return;}return;}
 if(game.state==State::Dead&&tap){game.state=State::Menu;return;}
 if(game.state==State::Paused&&tap){if(y<-12){game.state=State::Playing;game.target=game.player;if(game.mode==Mode::Tilt)calibrate();}else if(y<22){game.mode=game.mode==Mode::Touch?Mode::Tilt:Mode::Touch;game.target=game.player;game.setTilt({});if(game.mode==Mode::Tilt)calibrate();}else if(y<50){sound=!sound;}else game.state=State::Menu;return;}
 if(game.state!=State::Playing)return;
 if(tap&&y>92){game.state=State::Paused;return;}
 if(game.mode==Mode::Touch){if(t.isPressed()&&y<=92)game.setTarget({x,y});}
 else if(M5.Imu.update()){
  auto d=M5.Imu.getImuData();
  if(!imuReady){baseX=d.accel.x;baseY=d.accel.y;imuReady=true;}
  filteredX=.8f*filteredX+.2f*(d.accel.x-baseX);
  filteredY=.8f*filteredY+.2f*(d.accel.y-baseY);
  Vec v{filteredX,-filteredY};float l=v.len();game.setTilt(l<.07f?Vec{}:v.unit()*std::min(1.f,(l-.07f)/.35f));
 }
}
static void drawArena(){
 canvas.fillScreen(BG);
 ring({},98,0x39A7);ring({},94,GOLD);ring({},88,0x2947);
 for(int i=0;i<12;++i){float a=i*PI/6;Vec v{std::cos(a),std::sin(a)};line(v*94,v*99,GOLD);}
 for(int i=-80;i<=80;i+=16){float p=std::sqrt(88.f*88-i*i);line({float(i),-p},{float(i),p},0x10C4);line({-p,float(i)},{p,float(i)},0x10C4);}
 for(auto& s:game.stains)if(s.life>0&&s.p.len()<88)circle(s.p,s.size,s.kind?0x3B21:0x5008);
 float a=game.elapsed*2;
 for(auto& e:game.enemies)if(e.live){
  float r=e.kind==3?10:e.kind==2?5:4;
  float bob=std::sin(a*3+e.p.x)*1.2f;Vec p=e.p+Vec{0,bob};
  uint16_t color=e.flash>0?WHITE16:e.kind==1?GREEN:e.kind==2?0xA41F:e.kind==3?RED:0xB2A7;
  circle(p+Vec{0,2},r+1,0x0000);circle(p,r,color);ring(p,r+1,e.kind==3?GOLD:0x738C);
  circle(p+Vec{-r*.4f,-1},1,0xFFE0);circle(p+Vec{r*.4f,-1},1,0xFFE0);
  if(e.kind==3){line(p+Vec{-8,-6},p+Vec{-12,-14},GOLD);line(p+Vec{8,-6},p+Vec{12,-14},GOLD);}
 }
 for(auto& f:game.particles)if(f.life>0&&f.p.len()<100){float k=f.life/f.maxLife;circle(f.p,1+2*k,f.kind?GREEN:(k>.65f?0xFBC5:RED));}
 for(auto& s:game.strikes)if(s.life>0){Vec delta=s.to-s.from;Vec perp{-delta.y,delta.x};Vec mid=s.from+delta*.5f+perp*.13f;line(s.from,mid,PURPLE);line(mid,s.to,WHITE16);line(s.from+Vec{1,0},mid+Vec{1,0},0x7DFF);line(mid+Vec{1,0},s.to+Vec{1,0},0x7DFF);}
 if(game.mode==Mode::Touch&&(game.target-game.player).len()>3){ring(game.target,4,GOLD);ring(game.target,6,0x6B49);}
 Vec p=game.player;
 if(game.slash>0){float progress=1-game.slash/.24f,r=game.radius()*(.4f+.6f*progress),dir=std::atan2(game.attackDir.y,game.attackDir.x);
  for(int i=0;i<42;i++){float t=dir+i*2*PI/42+progress;Vec u{std::cos(t),std::sin(t)};Vec q=p+u*r;circle(q,2+2*(1-progress),PURPLE);circle(p+u*(r-2),1,WHITE16);}
  if(game.slash>.15f)ring(p,r+4,0x61B6);
 }
 circle(p+Vec{0,3},6,0);circle(p,5,game.invuln>0?RED:0xAD96);ring(p,6,GOLD);
 canvas.fillTriangle(X(p.x-5),Y(p.y+5),X(p.x+5),Y(p.y+5),X(p.x),Y(p.y-7),0x4A39);
 circle(p+Vec{0,-3},3,0xCE79);line(p,p+game.attackDir*11,WHITE16);
 char b[64];snprintf(b,sizeof b,"WAVE %lu   %02d",static_cast<unsigned long>(game.wave),int(std::max(0.f,game.duration()-game.time)));textAt(b,-104,GOLD,2);
 canvas.fillRoundRect(X(-43),Y(-95),S(86),S(4),S(2),0x3808);
 canvas.fillRoundRect(X(-43),Y(-95),S(86*game.hp/game.maxHP),S(4),S(2),RED);
 snprintf(b,sizeof b,"%lu KILLS   %s",static_cast<unsigned long>(game.kills),game.mode==Mode::Tilt?"TILT":"TOUCH");textAt(b,86,WHITE16,1);
 textAt("II  PAUSE",101,GOLD,2);
 if(game.bossWave())textAt(game.bossKilled?"BOSS SLAIN":"BOSS WAVE",-81,RED,1);
}
static void render(){
 if(!bufferOK)return;
 if(game.state==State::Playing)drawArena();
 else{
 canvas.fillScreen(BG);ring({},106,GOLD);ring({},101,0x4B29);
 if(game.state==State::Menu){textAt("ABYSS",-66,GOLD,4);textAt("CLOCK",-45,PURPLE,3);textAt("ENDLESS SURVIVAL",-29,WHITE16,1);panel("TOUCH","Tap destination",-11);panel("MOTION","Tilt to move",22);panel(sound?"SOUND ON":"SOUND OFF","Tap to toggle",61);}
 else if(game.state==State::Upgrade){textAt("CHOOSE A BLESSING",-69,GOLD,2);for(int i=0;i<3;i++){int k=game.choices[i];panel(names[k],descriptions[k],-39+i*34);}textAt("NEXT WAVE AWAITS",76,PURPLE,1);}
 else if(game.state==State::Dead){textAt("YOU FELL",-37,RED,4);char b[60];snprintf(b,sizeof b,"WAVE %lu  /  KILLS %lu",(unsigned long)game.wave,(unsigned long)game.kills);textAt(b,-7,GOLD,2);snprintf(b,sizeof b,"BEST KILLS %lu",(unsigned long)best);textAt(b,14,WHITE16,2);textAt("TAP TO RETURN",53,PURPLE,2);}
 else {textAt("PAUSED",-69,GOLD,3);panel("RESUME","Return to battle",-38);panel(game.mode==Mode::Touch?"SWITCH TO TILT":"SWITCH TO TOUCH","Recalibrates when needed",4);panel(sound?"SOUND ON":"SOUND OFF","Tap to toggle",35);textAt("EXIT RUN",70,RED,2);}
 }
 canvas.pushSprite(0,0);
}
static void audio(uint32_t now,bool attack,bool kill,bool wave){
 if(!sound||game.state==State::Paused||game.state==State::Menu||game.state==State::Dead)return;
 if(now-lastAudio<75)return;
 static const int notes[]={110,110,165,130,110,196,165,130,98,98,147,123,98,165,147,123};
 if(wave){M5.Speaker.tone(660,100);lastAudio=now;}
 else if(kill){M5.Speaker.tone(170,48);lastAudio=now;}
 else if(attack){M5.Speaker.tone(300,32);lastAudio=now;}
 else if(game.state==State::Playing&&now-lastAudio>=150){M5.Speaker.tone(notes[beat++%16],95);lastAudio=now;}
}
void setup(){
 auto cfg=M5.config();M5.begin(cfg);Serial.begin(115200);M5.Display.setRotation(0);M5.Display.setBrightness(100);
 W=M5.Display.width();H=M5.Display.height();canvas.setColorDepth(16);canvas.setPsram(true);bufferOK=canvas.createSprite(W,H)!=nullptr;
 M5.Speaker.setVolume(65);if(prefs.begin("abyss",false))best=prefs.getUInt("best",0);
 if(!bufferOK){M5.Display.fillScreen(0);M5.Display.setCursor(80,180);M5.Display.print("Framebuffer allocation failed");}
 lastTick=lastFrame=statAt=millis();
}
void loop(){
 if(!bufferOK){delay(100);return;}
 input();uint32_t now=millis();bool attack=false,kill=false,wave=false;static uint32_t accum=0;
 accum+=std::min<uint32_t>(now-lastTick,100);lastTick=now;
 while(accum>=20){auto before=game.state;game.step(.02f);accum-=20;attack|=game.attackEvent;kill|=game.killEvent;wave|=game.waveEvent;if(before==State::Playing&&game.state==State::Dead&&game.kills>best){best=game.kills;prefs.putUInt("best",best);}}
 audio(now,attack,kill,wave);
 if(now-lastFrame>=40){lastFrame=now;render();++frameCount;}
 if(now-statAt>=5000){Serial.printf("fps=%.1f heap=%u psram=%u\n",frameCount*1000.f/(now-statAt),(unsigned)ESP.getFreeHeap(),(unsigned)ESP.getFreePsram());statAt=now;frameCount=0;}
 delay(1);
}
