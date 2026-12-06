#include <Arduino.h>
#include <M5Unified.h>
#include <Preferences.h>
#include "game.hpp"
using namespace abyss;
static Game game;
static M5Canvas canvas(&M5.Display), backdrop(&M5.Display);
static constexpr int TILE=32, MAX_TILES=16;
static bool previous[MAX_TILES][MAX_TILES]{}, current[MAX_TILES][MAX_TILES]{};
static bool collecting=false, arenaValid=false, menuDirty=true;
static State shown=State::Menu;
static uint32_t pixelsSent=0, fullPixels=0, rectsSent=0;
static void mark(int x,int y,int w,int h);
static Preferences prefs;
static bool bufferOK=false,imuReady=false,sound=true;
static uint32_t best=0,lastTick=0,lastFrame=0,lastAudio=0,frameCount=0,statAt=0;
static float baseX=0,baseY=0,gx=0,gy=0,gz=1;
static uint32_t imuAt=0,rumbleUntil=0,lastBeat=0;
static bool rumbling=false,prefsOK=false,audioActive=false;
static uint32_t renderMicros=0,rendered=0;
static Vec animDir[48];
static int W=466,H=466,beat=0;
static const uint16_t BG=0x0862,GOLD=0xD58A,WHITE16=0xFFFF,PURPLE=0xB49F,RED=0xF166,GREEN=0x8EE3;
static int X(float x){return int(W/2+x*W/233.f);}
static int Y(float y){return int(H/2+y*H/233.f);}
static int S(float r){return std::max(1,int(r*W/233.f));}
static void circle(Vec p,float r,uint16_t c){int rr=S(r),x=X(p.x),y=Y(p.y);mark(x-rr-1,y-rr-1,2*rr+3,2*rr+3);canvas.fillCircle(x,y,rr,c);}
static void ring(Vec p,float r,uint16_t c){int rr=S(r),x=X(p.x),y=Y(p.y);mark(x-rr-1,y-rr-1,2*rr+3,2*rr+3);canvas.drawCircle(x,y,rr,c);}
static void line(Vec a,Vec b,uint16_t c){int x=X(a.x),y=Y(a.y),u=X(b.x),v=Y(b.y);mark(std::min(x,u)-1,std::min(y,v)-1,std::abs(x-u)+3,std::abs(y-v)+3);canvas.drawLine(x,y,u,v,c);}
static void textAt(const char* s,int y,uint16_t color=WHITE16,int size=2){canvas.setTextDatum(middle_center);canvas.setTextColor(color);canvas.setTextSize(size);int tw=canvas.textWidth(s),th=canvas.fontHeight();mark(W/2-tw/2-3,Y(y)-th/2-3,tw+6,th+6);canvas.drawString(s,W/2,Y(y));}
static void mark(int x,int y,int w,int h){
 if(!collecting||w<=0||h<=0||x>=W||y>=H||x+w<=0||y+h<=0)return;
 int x0=std::max(0,x)/TILE,y0=std::max(0,y)/TILE,x1=std::min(W-1,x+w-1)/TILE,y1=std::min(H-1,y+h-1)/TILE;
 for(int j=y0;j<=y1;++j)for(int i=x0;i<=x1;++i)current[j][i]=true;
}
// Coalesce adjacent dirty tiles on a row; clip at the panel boundary.
template<class F> static void dirtyRuns(bool both,F fn){
 for(int j=0;j<(H+TILE-1)/TILE;++j)for(int i=0;i<(W+TILE-1)/TILE;){
  auto dirty=[&](int k){return previous[j][k]||(both&&current[j][k]);};
  if(!dirty(i)){++i;continue;}int begin=i++;while(i<(W+TILE-1)/TILE&&dirty(i))++i;
  int x=begin*TILE,y=j*TILE;fn(x,y,std::min(W-x,(i-begin)*TILE),std::min(H-y,TILE));
 }
}
static void panel(const char* title,const char* desc,int y){int x=X(-76),yy=Y(y-13),w=S(152),h=S(26);canvas.fillRoundRect(x,yy,w,h,S(5),0x18A6);canvas.drawRoundRect(x,yy,w,h,S(5),GOLD);textAt(title,y-4,GOLD,2);textAt(desc,y+6,WHITE16,1);}
static void calibrate(){imuReady=false;imuAt=millis();game.setTilt({});}
static void motion(){
 if(!M5.Imu.isEnabled()){game.setTilt({});return;}
 uint32_t now=millis();
 if(!M5.Imu.update()){if(now-imuAt>200)game.setTilt({});return;}
 auto d=M5.Imu.getImuData();
 float ax=d.accel.x,ay=d.accel.y,az=d.accel.z;
 float norm=std::sqrt(ax*ax+ay*ay+az*az);
 if(!std::isfinite(norm)||norm<.1f){game.setTilt({});return;}
 ax/=norm;ay/=norm;az/=norm;
 if(!imuReady){gx=baseX=ax;gy=baseY=ay;gz=az;imuReady=true;imuAt=now;return;}
 float dt=std::min(.05f,(now-imuAt)*.001f);imuAt=now;
 // Integrate gravity in body coordinates, correcting gyro drift from accelerometer.
 float wx=d.gyro.x*PI/180,wy=d.gyro.y*PI/180,wz=d.gyro.z*PI/180;
 float nx=gx+(gy*wz-gz*wy)*dt,ny=gy+(gz*wx-gx*wz)*dt,nz=gz+(gx*wy-gy*wx)*dt;
 float mix=(norm>.8f&&norm<1.2f)?std::min(1.f,dt*5):0.f;
 gx=nx*(1-mix)+ax*mix;gy=ny*(1-mix)+ay*mix;gz=nz*(1-mix)+az*mix;
 float n=std::sqrt(gx*gx+gy*gy+gz*gz);if(n>.1f&&std::isfinite(n)){gx/=n;gy/=n;gz/=n;}else{calibrate();return;}
 Vec v{gx-baseX,-(gy-baseY)};float l=v.len();game.setTilt(l<.07f?Vec{}:v.unit()*std::min(1.f,(l-.07f)/.35f));
}
static void start(Mode mode){game.begin(mode,esp_random());if(mode==Mode::Tilt)calibrate();beat=0;}
static void input(){
 M5.update();
 auto t=M5.Touch.getDetail();
 bool tap=t.wasPressed();if(tap)menuDirty=true;
 float x=(t.x-W/2)*233.f/W,y=(t.y-H/2)*233.f/H;
 if(game.state==State::Menu&&tap){
  if(y>=-25&&y<=3)start(Mode::Touch);
  else if(y>=8&&y<=36&&M5.Imu.isEnabled())start(Mode::Tilt);
  else if(y>=48&&y<=74)sound=!sound;
  return;
 }
 if(game.state==State::Upgrade&&tap){for(int i=0;i<3;i++)if(std::abs(y-(-39+i*34))<=13&&std::abs(x)<=76){game.choose(i);if(game.mode==Mode::Tilt)calibrate();return;}return;}
 if(game.state==State::Dead&&tap){game.state=State::Menu;return;}
 if(game.state==State::Paused&&tap){if(y<-12){game.state=State::Playing;game.target=game.player;if(game.mode==Mode::Tilt)calibrate();}else if(y<22){if(M5.Imu.isEnabled()||game.mode==Mode::Tilt){game.mode=game.mode==Mode::Touch?Mode::Tilt:Mode::Touch;game.target=game.player;game.setTilt({});if(game.mode==Mode::Tilt)calibrate();}}else if(y<50){sound=!sound;}else game.state=State::Menu;return;}
 if(game.state!=State::Playing)return;
 if(tap&&y>92){game.state=State::Paused;return;}
 if(game.mode==Mode::Touch){if((tap||t.isPressed())&&y<=92)game.setTarget({x,y});}
 else motion();
}
static void triangle(Vec a,Vec b,Vec c,uint16_t col){int x=X(a.x),y=Y(a.y),u=X(b.x),v=Y(b.y),q=X(c.x),t=Y(c.y);int left=std::min(x,std::min(u,q)),top=std::min(y,std::min(v,t));mark(left-1,top-1,std::max(x,std::max(u,q))-left+3,std::max(y,std::max(v,t))-top+3);canvas.fillTriangle(x,y,u,v,q,t,col);}
static void drawBackground(){
 canvas.fillScreen(BG);
 for(int i=88;i>0;i-=8)circle({},i,0x0862+((88-i)/8%2)*0x0821);
 ring({},98,0x39A7);ring({},94,GOLD);ring({},88,0x2947);
 for(int i=0;i<12;++i){float a=i*PI/6;Vec v{std::cos(a),std::sin(a)};line(v*94,v*99,GOLD);}
 for(int i=-80;i<=80;i+=16){float p=std::sqrt(88.f*88-i*i);line({float(i),-p},{float(i),p},0x10C4);line({-p,float(i)},{p,float(i)},0x10C4);}
 for(int i=0;i<12;i++){Vec u=animDir[i*4],v{-u.y,u.x};Vec p=u*91;triangle(p+u*3,p-u*3+v*2,p-u*3-v*2,GOLD);}
 textAt("II  PAUSE",101,GOLD,2);
 backdrop.setClipRect(0,0,W,H);canvas.pushSprite(&backdrop,0,0);backdrop.clearClipRect();
}
static void drawArena(){
 for(auto& s:game.stains)if(s.life>0&&s.p.len()<88)circle(s.p,s.size,s.kind?0x3B21:0x5008);
 float a=game.elapsed*2;
 for(auto& e:game.enemies)if(e.live){
  float r=e.kind==3?10:e.kind==2?5:4;
  float bob=std::sin(a*3+e.p.x)*1.2f;Vec p=e.p+Vec{0,bob};
  uint16_t color=e.flash>0?WHITE16:e.kind==1?GREEN:e.kind==2?0xA41F:e.kind==3?RED:0xB2A7;
  circle(p+Vec{0,2},r+1,0);
  float gait=std::sin(a*4+e.p.x)*r*.22f;
  if(e.kind==1){circle(p,r,color);circle(p+Vec{-r*.4f,-r*.3f},r*.38f,0xBFE8);circle(p+Vec{gait,r*.7f},r*.6f,0x3482);}
  else if(e.kind==2){triangle(p+Vec{0,2},p+Vec{-r*1.6f,-r+gait},p+Vec{-r*.8f,r},color);triangle(p+Vec{0,2},p+Vec{r*1.6f,-r-gait},p+Vec{r*.8f,r},color);circle(p,r*.7f,color);}
  else {triangle(p+Vec{-r,r},p+Vec{r,r},p+Vec{0,-r},color);circle(p+Vec{0,-r*.4f},r*.7f,color);triangle(p+Vec{-r*.4f,-r*.7f},p+Vec{-r*1.3f,-r*1.5f},p+Vec{-r,-r*.2f},GOLD);triangle(p+Vec{r*.4f,-r*.7f},p+Vec{r*1.3f,-r*1.5f},p+Vec{r,-r*.2f},GOLD);}
  circle(p+Vec{-r*.35f,-1},1,0xFFE0);circle(p+Vec{r*.35f,-1},1,0xFFE0);
  if(e.slow>0)ring(p,r+2,0x7DFF);
  if(e.kind==3){line(p+Vec{-r,-r-7},p+Vec{r,-r-7},0x5008);line(p+Vec{-r,-r-7},p+Vec{-r+2*r*std::max(0.f,e.hp/e.maxHp),-r-7},RED);}
 }
 for(auto& f:game.particles)if(f.life>0&&f.p.len()<100){float k=f.life/f.maxLife;circle(f.p,1+2*k,f.kind==2?0x7DFF:f.kind==1?GREEN:(k>.65f?0xFBC5:RED));if(k>.45f)line(f.p,f.p-f.v*.035f,f.kind==2?WHITE16:f.kind==1?0x3B21:0x7808);}
 for(auto& s:game.strikes)if(s.life>0){Vec delta=s.to-s.from;Vec perp{-delta.y,delta.x};Vec mid=s.from+delta*.5f+perp*.13f;line(s.from,mid,PURPLE);line(mid,s.to,WHITE16);line(s.from+Vec{1,0},mid+Vec{1,0},0x7DFF);line(mid+Vec{1,0},s.to+Vec{1,0},0x7DFF);}
 if(game.mode==Mode::Touch&&(game.target-game.player).len()>3){ring(game.target,4,GOLD);ring(game.target,6,0x6B49);}
 Vec p=game.player;
 if(game.slash>0){float progress=1-game.slash/.24f,r=game.radius()*(.4f+.6f*progress);
  int phase=int(progress*12);for(int i=0;i<48;++i){Vec u=animDir[(i+phase)%48];Vec q=p+u*r;circle(q,1.2f+2*(1-progress),PURPLE);if(i%2==0)circle(p+u*(r-2),1,WHITE16);}
  if(game.slash>.15f)ring(p,r+4,0x61B6);
 }
 if(game.levels[Orbit])for(int n=0;n<std::min(4,1+game.levels[Orbit]);++n){float a=game.elapsed*3+n*2*PI/std::min(4,1+game.levels[Orbit]);Vec u{std::cos(a),std::sin(a)},v{-u.y,u.x},q=p+u*19;triangle(q+v*6,q-v*5+u*3,q-u*3,0xDEDF);line(q+v*6,q-v*5+u*3,GOLD);}
 circle(p+Vec{0,3},6,0);circle(p,5,game.invuln>0?RED:0xAD96);ring(p,6,GOLD);
 mark(X(p.x-6),Y(p.y-8),S(12)+2,S(15)+2);
 canvas.fillTriangle(X(p.x-5),Y(p.y+5),X(p.x+5),Y(p.y+5),X(p.x),Y(p.y-7),0x4A39);
 circle(p+Vec{0,-3},3,0xCE79);line(p,p+game.attackDir*11,WHITE16);
 char b[64];snprintf(b,sizeof b,"WAVE %lu   %02d",static_cast<unsigned long>(game.wave),int(std::max(0.f,game.duration()-game.time)));textAt(b,-98,GOLD,2);
 mark(X(-43)-1,Y(-89)-1,S(86)+2,S(4)+2);
 canvas.fillRoundRect(X(-43),Y(-89),S(86),S(4),S(2),0x3808);
 canvas.fillRoundRect(X(-43),Y(-89),S(86*game.hp/game.maxHP),S(4),S(2),RED);
 snprintf(b,sizeof b,"%lu KILLS   %s",static_cast<unsigned long>(game.kills),game.mode==Mode::Tilt?"TILT":"TOUCH");textAt(b,86,WHITE16,1);
 if(game.bossWave())textAt(game.bossKilled?"BOSS SLAIN":"BOSS WAVE",-82,RED,1);
}
static void render(){
 if(!bufferOK)return;
 if(game.state==State::Playing){
  bool full=!arenaValid||shown!=State::Playing;
  collecting=false;
  if(full){backdrop.pushSprite(&canvas,0,0);memset(previous,0,sizeof previous);}
  else dirtyRuns(false,[](int x,int y,int w,int h){canvas.setClipRect(x,y,w,h);backdrop.pushSprite(&canvas,0,0);});
  canvas.clearClipRect();memset(current,0,sizeof current);
  collecting=true;drawArena();collecting=false;
  if(full){canvas.pushSprite(0,0);pixelsSent+=W*H;++rectsSent;}
  else{
   M5.Display.startWrite();
   dirtyRuns(true,[](int x,int y,int w,int h){M5.Display.setClipRect(x,y,w,h);canvas.pushSprite(0,0);pixelsSent+=w*h;++rectsSent;});
   M5.Display.clearClipRect();M5.Display.endWrite();
  }
  fullPixels+=W*H;memcpy(previous,current,sizeof current);arenaValid=true;shown=game.state;return;
 }
 else{
 if(shown==game.state&&!menuDirty)return;
 arenaValid=false;shown=game.state;menuDirty=false;
 canvas.fillScreen(BG);ring({},106,GOLD);ring({},101,0x4B29);
 if(game.state==State::Menu){textAt("ABYSS",-66,GOLD,4);textAt("CLOCK",-45,PURPLE,3);textAt("ENDLESS SURVIVAL",-29,WHITE16,1);panel("TOUCH","Tap destination",-11);panel("MOTION",M5.Imu.isEnabled()?"Tilt to move":"IMU unavailable",22);panel(sound?"SOUND ON":"SOUND OFF","Tap to toggle",61);}
 else if(game.state==State::Upgrade){textAt("CHOOSE A BLESSING",-69,GOLD,2);for(int i=0;i<3;i++){int k=game.choices[i];panel(names[k],descriptions[k],-39+i*34);}textAt("NEXT WAVE AWAITS",76,PURPLE,1);}
 else if(game.state==State::Dead){textAt("YOU FELL",-37,RED,4);char b[60];snprintf(b,sizeof b,"WAVE %lu  /  KILLS %lu",(unsigned long)game.wave,(unsigned long)game.kills);textAt(b,-7,GOLD,2);snprintf(b,sizeof b,"BEST KILLS %lu",(unsigned long)best);textAt(b,14,WHITE16,2);textAt("TAP TO RETURN",53,PURPLE,2);}
 else {textAt("PAUSED",-69,GOLD,3);panel("RESUME","Return to battle",-38);panel(game.mode==Mode::Touch?"SWITCH TO TILT":"SWITCH TO TOUCH","Recalibrates when needed",4);panel(sound?"SOUND ON":"SOUND OFF","Tap to toggle",35);textAt("EXIT RUN",70,RED,2);}
 }
 canvas.pushSprite(0,0);pixelsSent+=W*H;fullPixels+=W*H;++rectsSent;
}
static int8_t slashPcm[960],impactPcm[1440];
static void initAudio(){
 uint32_t rng=42;for(unsigned i=0;i<sizeof slashPcm;++i){rng=rng*1664525u+1013904223u;float t=float(i)/sizeof slashPcm;slashPcm[i]=int8_t((int(rng>>24)-128)*(1-t)*.65f);}
 for(unsigned i=0;i<sizeof impactPcm;++i){rng=rng*1664525u+1013904223u;float t=float(i)/sizeof impactPcm;impactPcm[i]=int8_t((std::sin(i*.12f-i*i*.000025f)*65+(int(rng>>24)-128)*.25f)*(1-t));}
}
static void audio(uint32_t now,bool attack,bool kill,bool wave,bool hurt){
 bool active=game.state==State::Playing;
 if(rumbling&&(!active||int32_t(now-rumbleUntil)>=0)){M5.Power.setVibration(0);rumbling=false;}
 if(hurt&&active){M5.Power.setVibration(40);rumbling=true;rumbleUntil=now+65;}
 if(!sound){if(audioActive){M5.Speaker.stop();audioActive=false;}return;}
 if(!active){if(audioActive){M5.Speaker.stop(0);M5.Speaker.stop(2);if(!wave&&game.state!=State::Upgrade)M5.Speaker.stop(1);audioActive=false;}if(wave)M5.Speaker.tone(660,180,1,true);return;}
 audioActive=true;
 static const int notes[]={110,110,165,130,110,196,165,130,98,98,147,123,98,165,147,123};
 if(active&&now-lastBeat>=150){lastBeat=now;int note=notes[beat++%16];M5.Speaker.tone(note,120,0,true);if(beat%4==1)M5.Speaker.tone(note*2,100,2,true);}
 if(wave){M5.Speaker.tone(660,180,1,true);lastAudio=now;}
 else if(now-lastAudio>=75){if(kill||hurt){M5.Speaker.playRaw(impactPcm,sizeof impactPcm,16000,false,1,1,true);lastAudio=now;}else if(attack){M5.Speaker.playRaw(slashPcm,sizeof slashPcm,16000,false,1,1,true);lastAudio=now;}}
}
void setup(){
 auto cfg=M5.config();M5.begin(cfg);Serial.begin(115200);M5.Display.setRotation(0);M5.Display.setBrightness(80);for(int i=0;i<48;i++){float a=i*2*PI/48;animDir[i]={std::cos(a),std::sin(a)};}initAudio();
 W=M5.Display.width();H=M5.Display.height();canvas.setColorDepth(16);canvas.setPsram(true);bufferOK=W<=MAX_TILES*TILE&&H<=MAX_TILES*TILE&&canvas.createSprite(W,H)!=nullptr;
 backdrop.setColorDepth(16);backdrop.setPsram(true);bufferOK=bufferOK&&backdrop.createSprite(W,H)!=nullptr;
 if(bufferOK)drawBackground();
 M5.Speaker.setVolume(65);prefsOK=prefs.begin("abyss",false);if(prefsOK)best=prefs.getUInt("best",0);
 if(!bufferOK){M5.Display.fillScreen(0);M5.Display.setCursor(80,180);M5.Display.print("Framebuffer allocation failed");}
 Serial.printf("boot display=%dx%d psram=%u imu=%d buffers=%d\n",W,H,(unsigned)ESP.getFreePsram(),M5.Imu.isEnabled(),bufferOK);lastTick=lastFrame=statAt=millis();
}
void loop(){
 if(!bufferOK){delay(100);return;}
 input();uint32_t now=millis();bool attack=false,kill=false,wave=false,hurt=false;static uint32_t accum=0;
 accum+=std::min<uint32_t>(now-lastTick,100);lastTick=now;
 while(accum>=20){auto before=game.state;game.step(.02f);accum-=20;attack|=game.attackEvent;kill|=game.killEvent;wave|=game.waveEvent;hurt|=game.hurtEvent;if(before==State::Playing&&game.state==State::Dead&&game.kills>best){best=game.kills;if(prefsOK)prefs.putUInt("best",best);}}
 audio(now,attack,kill,wave,hurt);
 if(now-lastFrame>=40){lastFrame=now;uint32_t t=micros(),n=rectsSent;render();if(rectsSent!=n){++frameCount;++rendered;renderMicros+=micros()-t;}}
 if(now-statAt>=5000){Serial.printf("render_calls/s=%.1f heap=%u psram=%u dirty_pixels=%u full_pixels=%u rects=%u avg_render_us=%u\n",frameCount*1000.f/(now-statAt),(unsigned)ESP.getFreeHeap(),(unsigned)ESP.getFreePsram(),(unsigned)pixelsSent,(unsigned)fullPixels,(unsigned)rectsSent,(unsigned)(rendered?renderMicros/rendered:0));renderMicros=rendered=0;statAt=now;frameCount=0;pixelsSent=fullPixels=rectsSent=0;}
 delay(1);
}
