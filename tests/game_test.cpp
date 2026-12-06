#include "game.hpp"
#include <cassert>
#include <cstdio>
using namespace abyss;
static Game g;
int main(){
 g.begin(Mode::Touch,42);g.setTarget({30,0});
 for(int i=0;i<50;i++)g.step(.02f);
 assert(g.player.x>29&&g.player.x<=30.01f);
 g.setTarget({1000,1000});for(int i=0;i<300;i++)g.step(.02f);
 assert(g.player.len()<=R+.01f);
 g.begin(Mode::Tilt,42);g.setTilt({.5f,0});for(int i=0;i<50;i++)g.step(.02f);
 assert(g.player.x>20&&g.player.x<24);
 g.begin(Mode::Touch,1);g.enemies[0].live=true;g.enemies[0].p={10,0};g.enemies[0].hp=1;
 g.step(.02f);assert(g.kills==1&&g.killEvent);
 g.time=29.99f;g.step(.02f);assert(g.state==State::Upgrade);
 assert(g.choices[0]!=g.choices[1]&&g.choices[0]!=g.choices[2]&&g.choices[1]!=g.choices[2]);
 int k=g.choices[1];g.choose(1);assert(g.wave==2&&g.levels[k]==1&&g.state==State::Playing);
 g.choose(1);assert(g.wave==2);
 g.wave=5;g.time=3;g.step(.02f);assert(g.bossSpawned);
 g.time=30;g.step(.02f);assert(g.state==State::Playing);
 g.bossKilled=true;g.step(.02f);assert(g.state==State::Upgrade);
 g.begin(Mode::Touch,1);g.hp=1;g.enemies[0].live=true;g.enemies[0].p=g.player;g.enemies[0].hp=100;
 g.step(.02f);assert(g.state==State::Dead);
 g.begin(Mode::Touch,1);g.state=State::Paused;g.step(.02f);assert(g.time==0);
 g.begin(Mode::Touch,1);for(int i=0;i<10000;i++)g.burst({},0,45);
 assert(g.fxIndex>=0&&g.fxIndex<Game::FX);
 std::puts("game tests passed");
}
