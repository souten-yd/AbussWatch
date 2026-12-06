#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <new>
namespace abyss {
constexpr float PI=3.14159265f;
constexpr float R=88.f;
struct Vec {
 float x=0,y=0;
 Vec()=default; Vec(float a,float b):x(a),y(b){}
 Vec operator+(Vec b)const{return {x+b.x,y+b.y};}
 Vec operator-(Vec b)const{return {x-b.x,y-b.y};}
 Vec operator*(float k)const{return {x*k,y*k};}
 float len()const{return std::sqrt(x*x+y*y);}
 Vec unit()const{float l=len();return l>0.001f?(*this)*(1/l):Vec{};}
};
inline Vec bounded(Vec v,float r=R){float l=v.len();return l>r?v*(r/l):v;}
enum class State{Menu,Playing,Upgrade,Dead,Paused};
enum class Mode{Touch,Tilt};
enum Upgrade{Blade,Tempo,Reach,Heal,Thunder,Venom,Speed,Armor,Orbit,Frost,Count};
constexpr const char* names[]={"BLOOD BLADE","QUICKEN","WIDE ARC","VITALITY","THUNDER","VENOM","HASTE","IRON SKIN","MOON BLADES","FROST NOVA"};
constexpr const char* descriptions[]={"+8 attack","+12% attack speed","+7 attack radius","+30 max HP / heal","+1 lightning target","+1 venom burst","+8% move speed","+1 damage reduction","Orbiting damage blades","Slow nearby monsters"};
struct Enemy {Vec p;float hp=0,maxHp=0,speed=0,flash=0,slow=0;uint8_t kind=0;bool live=false;};
struct Particle{Vec p,v;float life=0,maxLife=0;uint8_t kind=0;};
struct Stain{Vec p;float life=0;uint8_t kind=0,size=0;};
struct Strike{Vec from,to;float life=0;uint8_t kind=0;};
struct Game {
 static constexpr int EN=80,FX=220,ST=48,STR=16;
 Enemy enemies[EN]{}; Particle particles[FX]{}; Stain stains[ST]{}; Strike strikes[STR]{};
 State state=State::Menu; Mode mode=Mode::Touch;
 Vec player,target,tilt,attackDir{1,0};
 uint32_t rng=1,wave=1,kills=0;
 float hp=100,maxHP=100,time=0,spawnTimer=0,attackTimer=0,slash=0,shake=0,invuln=0,elapsed=0,orbitTimer=0;
 int levels[Count]{},choices[3]{},fxIndex=0,stIndex=0,strIndex=0;
 bool hurtEvent=false,bossSpawned=false,bossKilled=false,attackEvent=false,killEvent=false,waveEvent=false;
 uint32_t random(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
 float rand01(){return (random()&65535)/65535.f;}
 float duration()const{return 30.f;}
 bool bossWave()const{return wave%5==0;}
 float radius()const{return std::min(65.f,29.f+7*levels[Reach]);}
 float damage()const{return 23.f+8.f*levels[Blade];}
 float interval()const{return std::max(.18f,.68f/(1.f+.12f*levels[Tempo]));}
 float speed()const{return std::min(95.f,49.f*(1+.08f*levels[Speed]));}
 void begin(Mode m,uint32_t seed){this->~Game();new(this) Game;mode=m;rng=seed?seed:1;state=State::Playing;}
 void setTarget(Vec v){target=bounded(v);}
 void setTilt(Vec v){tilt=bounded(v,1);}
 int maxLevel(int k)const{switch(k){case Tempo:return 24;case Reach:return 6;case Speed:return 12;case Armor:return 12;default:break;}return 10000;}
 void nextWave(){if(wave<1000000)++wave;time=spawnTimer=attackTimer=orbitTimer=0;bossSpawned=bossKilled=false;for(auto& e:enemies)e.live=false;for(auto& f:particles)f.life=0;for(auto& s:stains)s.life=0;for(auto& s:strikes)s.life=0;slash=0;invuln=1;state=State::Playing;target=player;tilt={};}
 void choose(int i){if(state!=State::Upgrade||i<0||i>2)return;int k=choices[i];if(levels[k]<maxLevel(k))++levels[k];if(k==Heal){maxHP=std::min(100000.f,maxHP+30);hp=maxHP;}else hp=std::min(maxHP,hp+10);nextWave();}
 void offer(){for(int i=0;i<3;++i){int eligible[Count],n=0;for(int k=0;k<Count;k++)if(levels[k]<maxLevel(k)&&(i==0||k!=choices[0])&&(i<2||k!=choices[1]))eligible[n++]=k;if(!n){for(int k=0;k<Count;k++)if((i==0||k!=choices[0])&&(i<2||k!=choices[1]))eligible[n++]=k;}choices[i]=eligible[random()%n];}state=State::Upgrade;waveEvent=true;}
 void burst(Vec p,uint8_t k,int n){for(int i=0;i<n;i++){auto& f=particles[fxIndex++%FX];float a=rand01()*2*PI,v=12+rand01()*60;f.p=p;f.v={std::cos(a)*v,std::sin(a)*v};f.life=f.maxLife=.25f+rand01()*.65f;f.kind=k;}fxIndex%=FX;}
 void stain(Vec p,uint8_t k){auto& s=stains[stIndex++%ST];s.p=p;s.life=4+rand01()*5;s.kind=k;s.size=2+random()%5;stIndex%=ST;}
 void bolt(Vec a,Vec b,uint8_t k){auto& s=strikes[strIndex++%STR];s.from=a;s.to=b;s.life=.22f;s.kind=k;strIndex%=STR;}
 bool spawn(bool boss=false){for(int i=boss?0:1;i<(boss?1:EN);++i){auto& e=enemies[i];if(!e.live){float a=rand01()*2*PI; e.p={std::cos(a)*(R+3),std::sin(a)*(R+3)};e.kind=boss?3:random()%3;float w=std::min(300.f,float(wave));e.hp=(boss?130:12+e.kind*7)+w*(boss?14:2.4f);e.maxHp=e.hp;e.slow=0;e.speed=boss?13:std::min(40.f,11.f+e.kind*4+w*.4f);e.flash=0;e.live=true;return true;}}return false;}
 void hurt(Enemy& e,float amount){if(!e.live)return;e.hp-=amount;e.flash=.12f;if(e.hp<=0){e.live=false;if(kills<UINT32_MAX)++kills;killEvent=true;burst(e.p,e.kind==1?1:0,e.kind==3?45:12);stain(e.p,e.kind==1?1:0);shake=std::max(shake,e.kind==3?.25f:.08f);if(e.kind==3)bossKilled=true;}}
 void attack(){attackEvent=true;slash=.24f;attackTimer=interval();Enemy* nearest=nullptr;float best=1e9f;for(auto& e:enemies)if(e.live){float d=(e.p-player).len();if(d<best){nearest=&e;best=d;}}if(nearest)attackDir=(nearest->p-player).unit();if(attackDir.len()<.01f)attackDir={1,0};for(auto& e:enemies)if(e.live&&(e.p-player).len()<=radius()){e.p=bounded(e.p+(e.p-player).unit()*5,R+3);hurt(e,damage());}
  if(levels[Thunder]){Vec origin=player;for(int n=0;n<std::min(6,levels[Thunder]);++n){Enemy* t=nullptr;float d=75;for(auto& e:enemies)if(e.live&&e.flash<=0){float l=(e.p-origin).len();if(l<d){d=l;t=&e;}}if(!t)break;bolt(origin,t->p,2);origin=t->p;hurt(*t,10+levels[Thunder]*5.f);}}
  if(levels[Frost]){for(auto& e:enemies)if(e.live&&(e.p-player).len()<radius()+12){e.slow=1.2f;hurt(e,3.f+levels[Frost]*2.f);}burst(player,2,8);}
  if(levels[Venom]&&nearest&&best<75){Vec p=nearest->p;burst(p,1,10);stain(p,1);for(auto& e:enemies)if(e.live&&(e.p-p).len()<18+std::min(12,levels[Venom]))hurt(e,5+levels[Venom]*3.f);}
 }
 void step(float dt){
  attackEvent=killEvent=waveEvent=hurtEvent=false;
  if(state!=State::Playing||!(dt>0))return;
  dt=std::min(dt,.05f);elapsed+=dt;time+=dt;
  Vec d=mode==Mode::Touch?target-player:tilt;
  float l=d.len(); if(mode==Mode::Touch)player=bounded(player+d.unit()*std::min(l,speed()*dt));else player=bounded(player+d*speed()*dt);
  invuln=std::max(0.f,invuln-dt);slash=std::max(0.f,slash-dt);shake=std::max(0.f,shake-dt);
  for(auto& p:particles)if(p.life>0){p.life-=dt;p.p=p.p+p.v*dt;p.v=p.v*(1-dt*2);}
  for(auto& s:stains)if(s.life>0)s.life-=dt;
  for(auto& s:strikes)if(s.life>0)s.life-=dt;
  if(bossWave()&&!bossSpawned&&time>=3){bossSpawned=spawn(true);}
  spawnTimer-=dt;if(spawnTimer<=0&&time<duration()){spawn();spawnTimer=std::max(.16f,.8f-.025f*std::min<uint32_t>(wave,25));}
  for(auto& e:enemies)if(e.live){e.flash=std::max(0.f,e.flash-dt);e.slow=std::max(0.f,e.slow-dt);Vec v=player-e.p;float r=e.kind==3?14:6;if(v.len()>r)e.p=e.p+v.unit()*e.speed*dt*(e.slow>0?.52f:1.f);
   if(v.len()<r+2&&invuln<=0){hp-=std::max(1.f,(e.kind==3?16.f:7.f)+std::min(15.f,wave*.25f)-levels[Armor]);invuln=.65f;shake=.16f;hurtEvent=true;burst(player,0,9);}}
  if(hp<=0){hp=0;state=State::Dead;return;}
  attackTimer-=dt;if(attackTimer<=0)attack();
  orbitTimer-=dt;if(levels[Orbit]&&orbitTimer<=0){orbitTimer=.24f;for(int n=0;n<std::min(4,1+levels[Orbit]);++n){float a=elapsed*3+n*2*PI/std::min(4,1+levels[Orbit]);Vec p=player+Vec{std::cos(a),std::sin(a)}*19;for(auto& e:enemies)if(e.live&&(e.p-p).len()<9)hurt(e,5+levels[Orbit]*3.f);}}

  if(time>=duration()&&(!bossWave()||bossKilled))offer();
 }
};
}
