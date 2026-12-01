#include "engine/UnitSystem.h"
#include <queue>
#include <algorithm>
#include <array>
#include <cstdlib>
namespace wc2 {
UnitSystem::UnitSystem(){units_.push_back({1,5,5,5,5,false,false,60,60,{},0,UnitRole::Worker,4,1,0});units_.push_back({2,7,5,7,5,false,false,80,80,{},0,UnitRole::Soldier,12,1,0});units_.push_back({3,6,7,6,7,false,false,80,80,{},0,UnitRole::Soldier,12,1,0});units_.push_back({4,15,10,15,10,false,false,80,80,{},1,UnitRole::Soldier,10,1,0});}
Unit* UnitSystem::at(int x,int y){for(auto&u:units_)if(u.hp>0&&u.x==x&&u.y==y)return &u;return nullptr;}
Unit* UnitSystem::selected(){for(auto&u:units_)if(u.selected)return &u;return nullptr;}
bool UnitSystem::occupied(int x,int y,int ignoreId)const{for(const auto&u:units_)if(u.hp>0&&u.id!=ignoreId&&u.x==x&&u.y==y)return true;return false;}
bool UnitSystem::selectAt(int x,int y){for(auto&u:units_)u.selected=false;if(auto*u=at(x,y)){u->selected=(u->team==0);return u->selected;}return false;}
bool UnitSystem::findPath(const Unit&u,int tx,int ty,const Map&m,std::vector<std::pair<int,int>>&out)const{
 if(!m.isWalkable(tx,ty)||occupied(tx,ty,u.id))return false;
 const int w=m.width(),h=m.height();std::vector<int> prev(static_cast<size_t>(w*h),-1);std::queue<int>q;auto index=[w](int x,int y){return y*w+x;};int start=index(u.x,u.y),goal=index(tx,ty);prev[start]=start;q.push(start);constexpr std::array<std::pair<int,int>,4> dirs{{{1,0},{-1,0},{0,1},{0,-1}}};
 while(!q.empty()){int cur=q.front();q.pop();if(cur==goal)break;int cx=cur%w,cy=cur/w;for(auto [dx,dy]:dirs){int nx=cx+dx,ny=cy+dy;if(nx<0||ny<0||nx>=w||ny>=h||!m.isWalkable(nx,ny)||occupied(nx,ny,u.id))continue;int ni=index(nx,ny);if(prev[ni]!=-1)continue;prev[ni]=cur;q.push(ni);}}
 if(prev[goal]==-1)return false;out.clear();for(int cur=goal;cur!=start;cur=prev[cur])out.emplace_back(cur%w,cur/w);std::reverse(out.begin(),out.end());return true;}
bool UnitSystem::orderMove(int x,int y,const Map&m){auto*u=selected();if(!u||x<0||y<0||x>=m.width()||y>=m.height())return false;std::vector<std::pair<int,int>> path;if(!findPath(*u,x,y,m,path))return false;u->targetX=x;u->targetY=y;u->path=std::move(path);u->moving=!u->path.empty();return true;}
bool UnitSystem::orderAttack(int enemyId,const Map&m){auto*u=selected();if(!u)return false;auto it=std::find_if(units_.begin(),units_.end(),[&](const Unit&e){return e.id==enemyId&&e.hp>0&&e.team!=u->team;});if(it==units_.end())return false;int dx=std::abs(u->x-it->x),dy=std::abs(u->y-it->y);if(dx+dy<=u->range){it->hp=std::max(0,it->hp-u->attack);return true;}int bestX=-1,bestY=-1,bestLen=999;std::vector<std::pair<int,int>> bestPath;for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy){if(std::abs(dx)+std::abs(dy)!=1)continue;int ax=it->x+dx,ay=it->y+dy;std::vector<std::pair<int,int>>candidate;if(ax<0||ay<0||ax>=m.width()||ay>=m.height()||occupied(ax,ay,u->id)||!m.isWalkable(ax,ay))continue;if(findPath(*u,ax,ay,m,candidate)&&int(candidate.size())<bestLen){bestLen=int(candidate.size());bestX=ax;bestY=ay;bestPath=std::move(candidate);}}if(bestX<0)return false;u->targetX=bestX;u->targetY=bestY;u->path=std::move(bestPath);u->moving=!u->path.empty();return true;}
void UnitSystem::update(const Map&m){for(auto&u:units_)if(u.hp>0&&u.team==0){if(u.cooldown>0)--u.cooldown;Unit*enemy=nullptr;int best=999;for(auto&e:units_)if(e.hp>0&&e.team!=u.team){int d=std::abs(u.x-e.x)+std::abs(u.y-e.y);if(d<=u.range&&d<best){best=d;enemy=&e;}}if(enemy&&!u.cooldown){enemy->hp=std::max(0,enemy->hp-u.attack);u.cooldown=12;u.moving=false;u.path.clear();continue;}}
 for(auto&u:units_){if(u.hp<=0||!u.moving||u.path.empty())continue;auto[nx,ny]=u.path.front();if(occupied(nx,ny,u.id)){u.moving=false;u.path.clear();continue;}u.x=nx;u.y=ny;u.path.erase(u.path.begin());if(u.path.empty())u.moving=false;}
}
}