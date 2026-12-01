#include "engine/Game.h"
#include "engine/Diagnostics.h"
#include "engine/AudioSystem.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <vector>
#include <string>
#if defined(__ANDROID__)
#include <jni.h>
#include <SDL3/SDL_system.h>
#endif
namespace wc2 {
namespace {
std::string androidMediaAssetsRoot(){
#if defined(__ANDROID__)
 JNIEnv*env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
 jobject activity=static_cast<jobject>(SDL_GetAndroidActivity());
 std::string mediaPath;
 if(env&&activity){
  jclass activityClass=env->GetObjectClass(activity);
  jmethodID getExternalMediaDirs=activityClass?env->GetMethodID(activityClass,"getExternalMediaDirs","()[Ljava/io/File;"):nullptr;
  if(getExternalMediaDirs&&!env->ExceptionCheck()){
   jobjectArray dirs=static_cast<jobjectArray>(env->CallObjectMethod(activity,getExternalMediaDirs));
   if(dirs&&!env->ExceptionCheck()){
    jclass fileClass=env->FindClass("java/io/File");
    jmethodID getAbsolutePath=fileClass?env->GetMethodID(fileClass,"getAbsolutePath","()Ljava/lang/String;"):nullptr;
    const jsize count=env->GetArrayLength(dirs);
    for(jsize i=0;getAbsolutePath&&!env->ExceptionCheck()&&i<count;++i){
     jobject dir=env->GetObjectArrayElement(dirs,i);
     if(!dir)continue;
     jstring path=static_cast<jstring>(env->CallObjectMethod(dir,getAbsolutePath));
     if(path&&!env->ExceptionCheck()){
      const char*utf=env->GetStringUTFChars(path,nullptr);
      if(utf){mediaPath.assign(utf);env->ReleaseStringUTFChars(path,utf);}
      env->DeleteLocalRef(path);
     }
     env->DeleteLocalRef(dir);
     if(!mediaPath.empty())break;
    }
    if(fileClass)env->DeleteLocalRef(fileClass);
    env->DeleteLocalRef(dirs);
   }
  }
  if(env->ExceptionCheck())env->ExceptionClear();
  if(activityClass)env->DeleteLocalRef(activityClass);
  env->DeleteLocalRef(activity);
 }
 if(!mediaPath.empty())return mediaPath+"/Warcraft2";
 const char*externalPath=SDL_GetAndroidExternalStoragePath();
 if(externalPath&&*externalPath)return std::string(externalPath)+"/Warcraft2";
#endif
 return {};
}
const char* roleName(UnitRole role){
 switch(role){case UnitRole::Worker:return "Worker";case UnitRole::Soldier:return "Soldier";case UnitRole::Archer:return "Archer";case UnitRole::Siege:return "Siege";case UnitRole::Scout:return "Scout";}
 return "Unit";
}
const char* buildingName(BuildingType type){
 switch(type){case BuildingType::TownHall:return "Town Hall";case BuildingType::Barracks:return "Barracks";case BuildingType::Farm:return "Farm";case BuildingType::GuardTower:return "Guard Tower";case BuildingType::Wall:return "Wall";case BuildingType::TechCenter:return "Tech Center";}
 return "Building";
}
SDL_Color roleColor(UnitRole role){
 switch(role){case UnitRole::Worker:return {85,185,95,255};case UnitRole::Soldier:return {225,190,65,255};case UnitRole::Archer:return {65,170,225,255};case UnitRole::Siege:return {205,105,55,255};case UnitRole::Scout:return {70,205,155,255};}
 return {220,220,220,255};
}
const char* terrainSpriteKey(TileType type){
 switch(type){case TileType::Grass:return "grass";case TileType::Water:return "water";case TileType::Forest:return "forest";case TileType::Dirt:return "dirt";case TileType::Rock:return "rock";case TileType::Gold:return "gold";}
 return "grass";
}
const char* unitSpriteKey(UnitRole role,int team){
 switch(role){
  case UnitRole::Worker:return team==1?"worker_orc":"worker_human";
  case UnitRole::Soldier:return team==1?"soldier_orc":"soldier_human";
  case UnitRole::Archer:return team==1?"archer_orc":"archer_human";
  case UnitRole::Siege:return team==1?"siege_orc":"siege_human";
  case UnitRole::Scout:return team==1?"scout_orc":"scout_human";
 }
 return nullptr;
}
const char* buildingSpriteKey(BuildingType type,int team){
 switch(type){
  case BuildingType::TownHall:return team==1?"townhall_orc":"townhall_human";
  case BuildingType::Barracks:return team==1?"barracks_orc":"barracks_human";
  case BuildingType::Farm:return team==1?"farm_orc":"farm_human";
  case BuildingType::GuardTower:return team==1?"guardtower_orc":"guardtower_human";
  case BuildingType::TechCenter:return team==1?"techcenter_orc":"techcenter_human";
  case BuildingType::Wall:return "wall";
 }
 return nullptr;
}
void debugText(SDL_Renderer*renderer,float x,float y,const char*value,SDL_Color color={240,240,240,255}){
 SDL_SetRenderDrawColor(renderer,color.r,color.g,color.b,color.a);
 SDL_RenderDebugText(renderer,x,y,value);
}
}
bool Game::initialize(){
 wc2Diagnostic("Game::initialize: starting explicit OpenGL ES 2 renderer test.");
 if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS|SDL_INIT_AUDIO)){
  const char*error=SDL_GetError();
  wc2Diagnostic((std::string("SDL_Init failed: ")+(error&&*error?error:"(empty)")).c_str());
  return false;
 }
 const char*videoDriver=SDL_GetCurrentVideoDriver();
 wc2Diagnostic((std::string("SDL video driver: ")+(videoDriver&&*videoDriver?videoDriver:"(unknown)")).c_str());
 const int renderDriverCount=SDL_GetNumRenderDrivers();
 wc2Diagnostic((std::string("SDL render drivers available: ")+std::to_string(renderDriverCount)).c_str());
 for(int i=0;i<renderDriverCount;++i){
  const char*driver=SDL_GetRenderDriver(i);
  wc2Diagnostic((std::string("SDL render driver[")+std::to_string(i)+"]: "+(driver?driver:"(null)")).c_str());
 }
 wc2Diagnostic("Creating SDL window with SDL_WINDOW_OPENGL for OpenGL ES.");
 window_=SDL_CreateWindow("Warcraft II - RTS",960,640,SDL_WINDOW_RESIZABLE|SDL_WINDOW_OPENGL);
 if(!window_){
  const char*error=SDL_GetError();
  wc2Diagnostic((std::string("SDL_CreateWindow with OPENGL failed: ")+(error&&*error?error:"(empty)")).c_str());
  return false;
 }
 wc2Diagnostic("SDL OpenGL window created. Requesting renderer name 'opengles2'.");
 renderer_=SDL_CreateRenderer(window_,"opengles2");
 if(!renderer_){
  const char*error=SDL_GetError();
  wc2Diagnostic((std::string("SDL_CreateRenderer failed for opengles2: ")+(error&&*error?error:"(empty)")).c_str());
  return false;
 }
 const char*rendererName=SDL_GetRendererName(renderer_);
 wc2Diagnostic((std::string("SDL_CreateRenderer(opengles2) succeeded. Actual renderer: ")+(rendererName?rendererName:"(unknown)")).c_str());
 int outputWidth=0,outputHeight=0;
 if(SDL_GetRenderOutputSize(renderer_,&outputWidth,&outputHeight)){
  wc2Diagnostic((std::string("OpenGL ES renderer output size: ")+std::to_string(outputWidth)+"x"+std::to_string(outputHeight)).c_str());
 }else{
  const char*error=SDL_GetError();
  wc2Diagnostic((std::string("SDL_GetRenderOutputSize failed: ")+(error&&*error?error:"(empty)")).c_str());
 }
 SDL_SetRenderVSync(renderer_,1);
 // Load user-managed textures from Android's visible app media directory first.
 // The folder is shared with file managers: Android/media/org.warcraft2.prototype/Warcraft2.
 const std::string mediaRoot=androidMediaAssetsRoot();
 if(!mediaRoot.empty()){
  SDL_CreateDirectory(mediaRoot.c_str());
  SDL_CreateDirectory((mediaRoot+"/sprites").c_str());
  SDL_CreateDirectory((mediaRoot+"/tiles").c_str());
 }
 // Keep the previous SDL private-storage location for compatibility with older installs.
 char* prefPath=SDL_GetPrefPath("Khalil","WarcraftII");
 std::string privateRoot;
 if(prefPath){
  privateRoot=std::string(prefPath)+"files_wr2/warcraft2";
  SDL_free(prefPath);
  SDL_CreateDirectory(privateRoot.c_str());
  SDL_CreateDirectory((privateRoot+"/sprites").c_str());
  SDL_CreateDirectory((privateRoot+"/tiles").c_str());
 }
 bool graphicsLoaded=!mediaRoot.empty()&&sprites_.load(renderer_,mediaRoot);
 if(!graphicsLoaded)graphicsLoaded=!privateRoot.empty()&&sprites_.load(renderer_,privateRoot);
 if(!graphicsLoaded)graphicsLoaded=sprites_.load(renderer_,"warcraft2");
 audio_.initialize(!mediaRoot.empty()?mediaRoot:privateRoot);
 if(graphicsLoaded)setStatus("Warcraft II graphics and audio loaded");
 else setStatus("Textures missing: copy W2SP files to Android/media/org.warcraft2.prototype/Warcraft2");
 return true;
}
void Game::setStatus(const char*message){statusMessage_=message?message:"";statusTicks_=180;}
void Game::clampCamera(int viewW,int viewH){
 const int cols=std::max(1,viewW/std::max(1,tileSize_));
 const int rows=std::max(1,viewH/std::max(1,tileSize_));
 cameraX_=std::clamp(cameraX_,0,std::max(0,map_.width()-cols));
 cameraY_=std::clamp(cameraY_,0,std::max(0,map_.height()-rows));
}
bool Game::queueTraining(UnitRole role,BuildingType producerType){
 int chosen=-1;
 for(const auto&building:buildings_.buildings())if(building.id==selectedBuildingId_&&building.hp>0&&building.team==0&&building.type==producerType)chosen=building.id;
 if(chosen<0)for(const auto&building:buildings_.buildings())if(building.hp>0&&building.team==0&&building.type==producerType&&building.constructionProgress>=100){chosen=building.id;break;}
 if(chosen<0){setStatus(producerType==BuildingType::TownHall?"No completed Town Hall":"No completed Barracks");return false;}
 if(!buildings_.trainUnit(chosen,role,economy_)){setStatus("Cannot train: check resources, technology or queue space");return false;}
 selectedBuildingId_=chosen;
 char message[80];std::snprintf(message,sizeof(message),"Queued %s at %s",roleName(role),buildingName(producerType));
 setStatus(message);audio_.playEffect();return true;
}
void Game::handleMapSelection(float x0,float y0,float x1,float y1){
 int w=0,h=0;if(!renderer_)return;SDL_GetRenderOutputSize(renderer_,&w,&h);
 if(w<=0||h<=0||tileSize_<=0)return;
 const int left=std::clamp(int(std::floor(std::min(x0,x1)/tileSize_))+cameraX_,0,map_.width()-1);
 const int right=std::clamp(int(std::floor(std::max(x0,x1)/tileSize_))+cameraX_,0,map_.width()-1);
 const int top=std::clamp(int(std::floor(std::min(y0,y1)/tileSize_))+cameraY_,0,map_.height()-1);
 const int bottom=std::clamp(int(std::floor(std::max(y0,y1)/tileSize_))+cameraY_,0,map_.height()-1);
 const int count=units_.selectInRect(left,top,right,bottom,false);
 selectedBuildingId_=-1;
 char message[72];std::snprintf(message,sizeof(message),"%d friendly unit(s) selected",count);setStatus(message);
}
void Game::issueContextOrder(int tx,int ty){
 if(units_.selectedCount()==0)return;
 const auto tile=map_.at(tx,ty).type;
 const bool resource=tile==TileType::Forest||tile==TileType::Gold;
 auto&all=units_.mutableUnits();std::vector<bool>original;original.reserve(all.size());
 for(const auto&unit:all)original.push_back(unit.selected);
 if(resource){
  for(auto&unit:all)unit.selected=unit.selected&&unit.role==UnitRole::Worker;
  if(units_.selectedCount()>0)units_.orderGatherSelected(tx,ty,map_,resources_,economy_);
 }
 for(std::size_t i=0;i<all.size();++i)all[i].selected=original[i]&&(!resource||all[i].role!=UnitRole::Worker);
 if(units_.selectedCount()>0)units_.orderMoveSelected(tx,ty,map_);
 for(std::size_t i=0;i<all.size()&&i<original.size();++i)all[i].selected=original[i];
 setStatus(resource?"Workers gather; combat units move to the area":"Group movement order issued");audio_.playEffect();
}
void Game::handleTap(float px,float py,bool right){
 int w=0,h=0;if(renderer_)SDL_GetRenderOutputSize(renderer_,&w,&h);
 if(px<0||py<0||px>=w||py>=h||tileSize_<=0)return;
 const int panelX=std::max(8,w-202);
 if(!right&&selectedBuildingId_>=0&&px>=panelX&&py>=8&&px<panelX+194&&py<158){
  for(auto&building:buildings_.mutableBuildings())if(building.id==selectedBuildingId_&&building.team==0&&building.hp>0){
   if(px>=panelX+158&&py>=48&&py<144){
    const int index=int((py-48)/12);
    if(index>=0&&std::size_t(index)<building.productionQueue.size()){
     if(buildings_.cancelTraining(building.id,std::size_t(index),economy_))setStatus("Production queue item cancelled (50% refund)");
    }
   }
   return;
  }
 }
 const int slotWidth=std::max(24,(w-16)/6);
 if(py>=h-116&&px>=8&&px<8+slotWidth*6){
  const int row=std::clamp(int((py-(h-112))/34),0,2);
  const int visualSlot=row*6+std::clamp(int((px-8)/slotWidth),0,5);
  static constexpr int commandSlots[18]={0,1,2,3,6,7,8,9,4,5,10,11,12,13,14,15,16,17};
  const int slot=commandSlots[visualSlot];
  if(slot>=13&&slot<=16){int group=slot-13;if(savedGroups_[group].empty()){for(const auto&u:units_.units())if(u.hp>0&&u.team==0&&u.selected)savedGroups_[group].push_back(u.id);char msg[80];std::snprintf(msg,sizeof(msg),"Saved selection to G%d",group+1);setStatus(msg);}else{units_.clearSelection();for(auto&u:units_.mutableUnits())if(u.hp>0&&u.team==0&&std::find(savedGroups_[group].begin(),savedGroups_[group].end(),u.id)!=savedGroups_[group].end())u.selected=true;char msg[80];std::snprintf(msg,sizeof(msg),"Selected G%d",group+1);setStatus(msg);}return;}if(slot==17){formationMode_=(formationMode_+1)%3;const char*names[]={"LINE","COLUMN","WEDGE"};setStatus(names[formationMode_]);return;}switch(slot){
   case 0:commandMode_=0;buildMode_=false;setStatus("Selection mode: tap a unit or drag a selection box");break;
   case 1:commandMode_=1;buildMode_=false;setStatus("Attack-move: tap a destination or enemy");break;
   case 2:buildingChoice_=BuildingType::Farm;buildMode_=true;setStatus("Farm placement: tap a clear tile");break;
   case 3:buildingChoice_=BuildingType::Barracks;buildMode_=true;setStatus("Barracks placement: tap a clear tile");break;
   case 4:queueTraining(UnitRole::Soldier,BuildingType::Barracks);buildMode_=false;break;
   case 5:queueTraining(UnitRole::Worker,BuildingType::TownHall);buildMode_=false;break;
   case 6:buildingChoice_=BuildingType::GuardTower;buildMode_=true;setStatus("Guard Tower placement: tap a clear tile");break;
   case 7:buildingChoice_=BuildingType::Wall;buildMode_=true;setStatus("Wall placement: tap a clear tile");break;
   case 8:buildingChoice_=BuildingType::TechCenter;buildMode_=true;setStatus("Tech Center placement: tap a clear tile");break;
   case 9:if(buildings_.researchUpgrade(0,units_.mutableUnits(),economy_))setStatus("Upgrade researched");else setStatus("Upgrade unavailable: Tech Center or resources required");buildMode_=false;break;
   case 10:queueTraining(UnitRole::Archer,BuildingType::Barracks);buildMode_=false;break;
   case 11:queueTraining(UnitRole::Siege,BuildingType::Barracks);buildMode_=false;break;
   case 12:queueTraining(UnitRole::Scout,BuildingType::Barracks);buildMode_=false;break;
   default:break;
  }
  return;
 }
 const int tx=int(px/tileSize_)+cameraX_,ty=int(py/tileSize_)+cameraY_;
 if(tx<0||ty<0||tx>=map_.width()||ty>=map_.height())return;
 if(buildMode_){
  if(buildings_.place(tx,ty,buildingChoice_,map_,economy_)){
   buildMode_=false;const int id=buildings_.buildings().back().id;
   buildings_.assignBuilder(id,units_.mutableUnits(),map_);setStatus("Building placed; worker assigned when available");audio_.playEffect();
  }else setStatus("Cannot build here: blocked tile or insufficient resources");
  return;
 }
 Unit*target=units_.at(tx,ty);
 if(target&&target->team!=0&&units_.selectedCount()>0){
  if(units_.orderAttackSelected(target->id,map_)){
   setStatus("Selected combat units attacking target");
   audio_.playEffect();
  }else setStatus("No combat units in selection");
  return;
 }
 if(target&&target->team==0){
  units_.selectAt(tx,ty);selectedBuildingId_=-1;
  setStatus("Friendly unit selected");audio_.playEffect();return;
 }
 for(const auto&building:buildings_.buildings())if(building.hp>0&&building.x==tx&&building.y==ty){
  selectedBuildingId_=building.team==0?building.id:-1;units_.clearSelection();
  setStatus(building.team==0?"Building selected - production panel opened":"Enemy building");return;
 }
 if(units_.selectedCount()>0&&!right&&commandMode_==0&&!target&&units_.selectedCount()>1&&units_.orderFormationSelected(tx,ty,formationMode_,map_)){setStatus("Formation movement order issued");audio_.playEffect();return;}if(units_.selectedCount()>0&&(right||commandMode_==1||!target)){
  issueContextOrder(tx,ty);return;
 }
 if(right)setStatus("Select friendly units before issuing an order");
 else{units_.clearSelection();selectedBuildingId_=-1;}
}
void Game::run(){
 wc2Diagnostic(running_ ? "Game::run entered with running_=true." : "Game::run entered with running_=false.");
 SDL_Event event{};
 while(running_){
  while(SDL_PollEvent(&event)){
   if(event.type==SDL_EVENT_QUIT){
    wc2Diagnostic("Game loop received SDL_EVENT_QUIT; setting running_=false.");
    running_=false;
   }
   else if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat){
    switch(event.key.key){
     case SDLK_ESCAPE:if(buildMode_){buildMode_=false;setStatus("Build mode cancelled");}else running_=false;break;
     case SDLK_W:case SDLK_UP:cameraY_-=2;break;
     case SDLK_S:case SDLK_DOWN:cameraY_+=2;break;
     case SDLK_A:case SDLK_LEFT:cameraX_-=2;break;
     case SDLK_D:case SDLK_RIGHT:cameraX_+=2;break;
     case SDLK_EQUALS:case SDLK_PLUS:zoom_=std::min(2.5f,zoom_+0.1f);break;
     case SDLK_MINUS:zoom_=std::max(0.5f,zoom_-0.1f);break;
     case SDLK_F:buildingChoice_=BuildingType::Farm;buildMode_=true;break;
     case SDLK_B:buildingChoice_=BuildingType::Barracks;buildMode_=true;break;
     case SDLK_H:queueTraining(UnitRole::Worker,BuildingType::TownHall);break;
     case SDLK_G:buildingChoice_=BuildingType::GuardTower;buildMode_=true;break;
     case SDLK_L:buildingChoice_=BuildingType::Wall;buildMode_=true;break;
     case SDLK_Y:buildingChoice_=BuildingType::TechCenter;buildMode_=true;break;
     case SDLK_U:if(!buildings_.researchUpgrade(0,units_.mutableUnits(),economy_))setStatus("Upgrade unavailable");break;
     case SDLK_T:queueTraining(UnitRole::Soldier,BuildingType::Barracks);break;
     default:break;
    }
   }else if(event.type==SDL_EVENT_MOUSE_WHEEL){
    zoom_=std::clamp(zoom_+event.wheel.y*0.1f,0.5f,2.5f);
   }else if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN){
    if(event.button.button==SDL_BUTTON_RIGHT)handleTap(event.button.x,event.button.y,true);
    else if(event.button.button==SDL_BUTTON_MIDDLE){middleDragging_=true;mouseLastX_=event.button.x;mouseLastY_=event.button.y;}
    else if(event.button.button==SDL_BUTTON_LEFT){
     mousePressed_=true;mouseMoved_=false;mouseStartX_=mouseLastX_=event.button.x;mouseStartY_=mouseLastY_=event.button.y;
     int rw=0,rh=0;SDL_GetRenderOutputSize(renderer_,&rw,&rh);
     mouseOnMap_=event.button.y<rh-116&&!(event.button.x>=std::max(8,rw-202)&&event.button.y<158);
    }
   }else if(event.type==SDL_EVENT_MOUSE_MOTION){
    if(middleDragging_){
     cameraX_-=int((event.motion.x-mouseLastX_)/std::max(1,tileSize_));
     cameraY_-=int((event.motion.y-mouseLastY_)/std::max(1,tileSize_));
     mouseLastX_=event.motion.x;mouseLastY_=event.motion.y;
    }else if(mousePressed_&&mouseOnMap_){
     mouseLastX_=event.motion.x;mouseLastY_=event.motion.y;
     if(std::abs(mouseLastX_-mouseStartX_)+std::abs(mouseLastY_-mouseStartY_)>9.0f)mouseMoved_=true;
    }
   }else if(event.type==SDL_EVENT_MOUSE_BUTTON_UP){
    if(event.button.button==SDL_BUTTON_MIDDLE)middleDragging_=false;
    else if(event.button.button==SDL_BUTTON_LEFT&&mousePressed_){
     if(mouseMoved_&&mouseOnMap_)handleMapSelection(mouseStartX_,mouseStartY_,event.button.x,event.button.y);
     else handleTap(event.button.x,event.button.y,false);
     mousePressed_=false;mouseOnMap_=false;mouseMoved_=false;
    }
   }else if(event.type==SDL_EVENT_FINGER_DOWN){
    if(touchCount_<2){
     const int index=touchCount_++;touchFingerIds_[index]=event.tfinger.fingerID;touchX_[index]=event.tfinger.x;touchY_[index]=event.tfinger.y;
     if(touchCount_==1){touchStartX_=touchX_[0];touchStartY_=touchY_[0];touchMoved_=false;}
     else{
      const float dx=touchX_[1]-touchX_[0],dy=touchY_[1]-touchY_[0];
      pinchDistance_=std::sqrt(dx*dx+dy*dy);pinchMidX_=(touchX_[0]+touchX_[1])*0.5f;pinchMidY_=(touchY_[0]+touchY_[1])*0.5f;touchMoved_=true;
     }
    }
   }else if(event.type==SDL_EVENT_FINGER_MOTION){
    int index=-1;for(int i=0;i<touchCount_;++i)if(touchFingerIds_[i]==event.tfinger.fingerID)index=i;
    if(index>=0){
     touchX_[index]=event.tfinger.x;touchY_[index]=event.tfinger.y;
     if(touchCount_==1){
      if(std::abs(touchX_[0]-touchStartX_)+std::abs(touchY_[0]-touchStartY_)>0.018f)touchMoved_=true;
     }else if(touchCount_==2){
      const float dx=touchX_[1]-touchX_[0],dy=touchY_[1]-touchY_[0];
      const float distance=std::sqrt(dx*dx+dy*dy),midX=(touchX_[0]+touchX_[1])*0.5f,midY=(touchY_[0]+touchY_[1])*0.5f;
      int rw=0,rh=0;SDL_GetRenderOutputSize(renderer_,&rw,&rh);
      const float focusX=midX*rw,focusY=midY*rh;
      const float oldTile=float(std::max(1,tileSize_));
      const float worldX=float(cameraX_)+focusX/oldTile;
      const float worldY=float(cameraY_)+focusY/oldTile;
      cameraX_-=int((midX-pinchMidX_)*rw/oldTile);
      cameraY_-=int((midY-pinchMidY_)*rh/oldTile);
      if(pinchDistance_>0.0001f)zoom_=std::clamp(zoom_*(distance/pinchDistance_),0.5f,2.5f);
      const int newTile=std::clamp(int(std::min(rw/24,rh/18)*zoom_),8,64);
      cameraX_=int(std::floor(worldX-focusX/std::max(1,newTile)));
      cameraY_=int(std::floor(worldY-focusY/std::max(1,newTile)));
      pinchDistance_=distance;pinchMidX_=midX;pinchMidY_=midY;
     }
    }
   }else if(event.type==SDL_EVENT_FINGER_UP){
    int index=-1;for(int i=0;i<touchCount_;++i)if(touchFingerIds_[i]==event.tfinger.fingerID)index=i;
    if(index>=0){
     if(touchCount_==1){
      int rw=0,rh=0;SDL_GetRenderOutputSize(renderer_,&rw,&rh);
      if(!touchMoved_)handleTap(event.tfinger.x*rw,event.tfinger.y*rh,false);
      else handleMapSelection(touchStartX_*rw,touchStartY_*rh,event.tfinger.x*rw,event.tfinger.y*rh);
      touchCount_=0;
     }else{
      const int remaining=1-index;touchFingerIds_[0]=touchFingerIds_[remaining];touchX_[0]=touchX_[remaining];touchY_[0]=touchY_[remaining];
      touchCount_=1;touchStartX_=touchX_[0];touchStartY_=touchY_[0];touchMoved_=true;
     }
    }
   }
  }
  ai_.update(map_,units_,resources_,aiEconomy_,buildings_);
 std::vector<int> visionSources,visionRadii;for(const auto&u:units_.units())if(u.hp>0&&u.team==0){visionSources.push_back(u.y*map_.width()+u.x);visionRadii.push_back(u.role==UnitRole::Scout?9:u.role==UnitRole::Archer?6:u.role==UnitRole::Siege?5:5);}for(const auto&b:buildings_.buildings())if(b.hp>0&&b.team==0){visionSources.push_back(b.y*map_.width()+b.x);visionRadii.push_back(b.type==BuildingType::GuardTower?8:5);}fog_.update(map_,visionSources,visionRadii);
  units_.update(map_,resources_,economy_,aiEconomy_);
  buildings_.updateConstruction(units_.mutableUnits(),map_);
  buildings_.updateProduction(units_.mutableUnits(),map_);
  buildings_.updateCombat(units_.mutableUnits(),map_);
  render();
  if(statusTicks_>0)--statusTicks_;
  SDL_Delay(16);
 }
 wc2Diagnostic("Game::run loop exited.");
}
void Game::render(){
 SDL_SetRenderDrawColor(renderer_,18,25,35,255);SDL_RenderClear(renderer_);
 int w=0,h=0;SDL_GetRenderOutputSize(renderer_,&w,&h);if(w<=0||h<=0){SDL_RenderPresent(renderer_);return;}
 tileSize_=std::clamp(int(std::min(w/24,h/18)*zoom_),8,64);clampCamera(w,h);
 const int cols=w/tileSize_+1,rows=h/tileSize_+1;
 const SDL_Color terrain[]={{80,145,68,255},{45,95,160,255},{30,90,42,255},{130,100,65,255},{95,95,95,255},{210,175,40,255}};
 for(int y=0;y<rows;++y)for(int x=0;x<cols;++x){
  const int mx=x+cameraX_,my=y+cameraY_;if(mx>=map_.width()||my>=map_.height())continue;
  const auto tileType=map_.at(mx,my).type;const auto color=terrain[int(tileType)];
  SDL_FRect tile{float(x*tileSize_),float(y*tileSize_),float(tileSize_),float(tileSize_)};
  if(!sprites_.drawTerrain(renderer_,terrainSpriteKey(tileType),tile)){
   SDL_SetRenderDrawColor(renderer_,color.r,color.g,color.b,color.a);SDL_RenderFillRect(renderer_,&tile);
  }
  SDL_SetRenderDrawColor(renderer_,std::max(0,int(color.r)-15),std::max(0,int(color.g)-15),std::max(0,int(color.b)-15),100);SDL_RenderRect(renderer_,&tile);
  const auto visibility=fog_.at(mx,my);if(visibility==Visibility::Hidden){SDL_SetRenderDrawColor(renderer_,5,7,12,255);SDL_RenderFillRect(renderer_,&tile);}else if(visibility==Visibility::Explored){SDL_SetRenderDrawColor(renderer_,10,12,18,150);SDL_RenderFillRect(renderer_,&tile);}
 }
 for(const auto&building:buildings_.buildings()){
  if(building.team==1&&!fog_.visible(building.x,building.y))continue;
  if(building.hp<=0||building.x<cameraX_||building.y<cameraY_||building.x>=cameraX_+cols||building.y>=cameraY_+rows)continue;
  SDL_FRect rect{float((building.x-cameraX_)*tileSize_+2),float((building.y-cameraY_)*tileSize_+2),float(tileSize_-4),float(tileSize_-4)};
  const SDL_Color color=building.team==1?SDL_Color{185,55,55,255}:building.type==BuildingType::TownHall?SDL_Color{180,155,70,255}:building.type==BuildingType::Barracks?SDL_Color{155,85,60,255}:building.type==BuildingType::GuardTower?SDL_Color{80,125,205,255}:building.type==BuildingType::Wall?SDL_Color{115,115,120,255}:building.type==BuildingType::TechCenter?SDL_Color{100,130,190,255}:SDL_Color{185,165,85,255};
  const float centerX=(float(building.x-cameraX_)+0.5f)*tileSize_;
  const float centerY=(float(building.y-cameraY_)+0.5f)*tileSize_;
  const char* spriteKey=buildingSpriteKey(building.type,building.team);
  const bool textured=spriteKey&&sprites_.drawSprite(renderer_,spriteKey,0,centerX,centerY,float(tileSize_)/64.0f);
  if(!textured){SDL_SetRenderDrawColor(renderer_,color.r,color.g,color.b,255);SDL_RenderFillRect(renderer_,&rect);}
  SDL_FRect progress{rect.x,rect.y+rect.h-4,rect.w*std::clamp(building.constructionProgress,0,100)/100.0f,4};
  SDL_SetRenderDrawColor(renderer_,55,225,95,255);SDL_RenderFillRect(renderer_,&progress);
  if(building.queueCount>0){SDL_SetRenderDrawColor(renderer_,245,225,55,255);SDL_FRect queueMark{rect.x,rect.y,6,6};SDL_RenderFillRect(renderer_,&queueMark);}
  if(building.id==selectedBuildingId_){SDL_SetRenderDrawColor(renderer_,255,255,255,255);SDL_RenderRect(renderer_,&rect);}
 }
 for(const auto&unit:units_.units()){
  if(unit.team==1&&!fog_.visible(unit.x,unit.y))continue;
  if(unit.hp<=0||unit.x<cameraX_||unit.y<cameraY_||unit.x>=cameraX_+cols||unit.y>=cameraY_+rows)continue;
  SDL_FRect rect{float((unit.x-cameraX_)*tileSize_+tileSize_/4),float((unit.y-cameraY_)*tileSize_+tileSize_/4),float(tileSize_/2),float(tileSize_/2)};
  SDL_Color color=unit.team==1?SDL_Color{190,45,45,255}:roleColor(unit.role);
  const char* spriteKey=unitSpriteKey(unit.role,unit.team);
  const std::size_t frames=spriteKey?sprites_.spriteFrameCount(spriteKey):0;
  const bool activeAnimation=unit.moving||unit.cooldown>0||unit.task==WorkerTask::Attack||unit.task==WorkerTask::AttackBuilding;
  const std::size_t frame=frames>1&&activeAnimation
   ?static_cast<std::size_t>((SDL_GetTicks()/180)%frames):0;
  const float centerX=(float(unit.x-cameraX_)+0.5f)*tileSize_;
  const float centerY=(float(unit.y-cameraY_)+0.5f)*tileSize_;
  const bool textured=spriteKey&&sprites_.drawSprite(renderer_,spriteKey,frame,centerX,centerY,float(tileSize_)/64.0f);
  if(!textured){SDL_SetRenderDrawColor(renderer_,color.r,color.g,color.b,255);SDL_RenderFillRect(renderer_,&rect);}
  SDL_FRect hp{rect.x,rect.y-4,float(tileSize_/2),2};SDL_SetRenderDrawColor(renderer_,95,25,25,255);SDL_RenderFillRect(renderer_,&hp);
  hp.w*=float(std::clamp(unit.hp,0,unit.maxHp))/float(std::max(1,unit.maxHp));SDL_SetRenderDrawColor(renderer_,45,220,75,255);SDL_RenderFillRect(renderer_,&hp);
  if(unit.selected){SDL_SetRenderDrawColor(renderer_,255,255,255,255);SDL_RenderRect(renderer_,&rect);}
 }
 auto drawProjectile=[&](const Projectile&projectile){
  const int sx=int(std::floor(projectile.x-cameraX_+0.5f)),sy=int(std::floor(projectile.y-cameraY_+0.5f));
  if(sx<0||sy<0||sx>=cols||sy>=rows)return;
  SDL_SetRenderDrawColor(renderer_,projectile.targetsBuilding?255:245,projectile.targetsBuilding?135:225,projectile.targetsBuilding?45:90,255);
  SDL_FRect shot{float(sx*tileSize_+tileSize_/3),float(sy*tileSize_+tileSize_/3),float(std::max(3,tileSize_/3)),float(std::max(3,tileSize_/3))};SDL_RenderFillRect(renderer_,&shot);
 };
 for(const auto&projectile:units_.projectiles())drawProjectile(projectile);
 for(const auto&projectile:buildings_.projectiles())drawProjectile(projectile);
 if(mousePressed_&&mouseMoved_&&mouseOnMap_){
  SDL_FRect box{std::min(mouseStartX_,mouseLastX_),std::min(mouseStartY_,mouseLastY_),std::abs(mouseLastX_-mouseStartX_),std::abs(mouseLastY_-mouseStartY_)};
  SDL_SetRenderDrawColor(renderer_,245,235,120,230);SDL_RenderRect(renderer_,&box);
 }
 if(touchCount_==1&&touchMoved_){
  int rw=0,rh=0;SDL_GetRenderOutputSize(renderer_,&rw,&rh);
  SDL_FRect box{std::min(touchStartX_,touchX_[0])*rw,std::min(touchStartY_,touchY_[0])*rh,std::abs(touchX_[0]-touchStartX_)*rw,std::abs(touchY_[0]-touchStartY_)*rh};
  SDL_SetRenderDrawColor(renderer_,245,235,120,230);SDL_RenderRect(renderer_,&box);
 }
 // Resource and command HUD.
 SDL_SetRenderDrawColor(renderer_,22,28,38,235);SDL_FRect resourcePanel{8,8,220,48};SDL_RenderFillRect(renderer_,&resourcePanel);
 const auto stock=economy_.stock();char text[96];
 std::snprintf(text,sizeof(text),"GOLD %d    WOOD %d",stock.gold,stock.wood);debugText(renderer_,16,16,text);
 std::snprintf(text,sizeof(text),"UNITS %d   MODE %s",units_.selectedCount(),commandMode_==1?"ATTACK-MOVE":"SELECT");debugText(renderer_,16,31,text,{190,210,225,255});
 const int slotWidth=std::max(24,(w-16)/6);
 SDL_SetRenderDrawColor(renderer_,18,24,35,245);SDL_FRect commandPanel{8,float(h-116),float(slotWidth*6),110};SDL_RenderFillRect(renderer_,&commandPanel);
 static const char*labels[]={"SELECT","ATTACK","FARM","BARRACK","TOWER","WALL","TECH","UPGRADE","SOLDIER","WORKER","ARCHER","SIEGE","SCOUT","GROUP 1","GROUP 2","GROUP 3","GROUP 4","FORM"};
 static constexpr int visualToCommand[18]={0,1,2,3,6,7,8,9,4,5,10,11,12,13,14,15,16,17};
 static const SDL_Color buttonColors[]={{65,125,210,255},{175,75,45,255},{190,145,40,255},{160,80,50,255},{90,90,180,255},{80,140,150,255},{190,100,35,255},{120,120,120,255},{80,120,190,255},{180,160,45,255},{50,150,210,255},{170,75,45,255},{70,180,150,255},{75,95,150,255},{75,95,150,255},{75,95,150,255},{75,95,150,255},{145,75,145,255}};
 for(int visual=0;visual<18;++visual){
  const int i=visualToCommand[visual],col=visual%6,row=visual/6;
  SDL_SetRenderDrawColor(renderer_,buttonColors[i].r,buttonColors[i].g,buttonColors[i].b,255);
  SDL_FRect button{float(8+col*slotWidth+2),float(h-112+row*34),float(slotWidth-4),30};SDL_RenderFillRect(renderer_,&button);
  SDL_SetRenderDrawColor(renderer_,255,255,255,80);SDL_RenderRect(renderer_,&button);
  debugText(renderer_,button.x+3,button.y+11,labels[i]);
  const bool active=(i==0&&commandMode_==0&&!buildMode_)||(i==1&&commandMode_==1)||(i==2&&buildMode_&&buildingChoice_==BuildingType::Farm)||(i==3&&buildMode_&&buildingChoice_==BuildingType::Barracks)||(i==6&&buildMode_&&buildingChoice_==BuildingType::GuardTower)||(i==7&&buildMode_&&buildingChoice_==BuildingType::Wall)||(i==8&&buildMode_&&buildingChoice_==BuildingType::TechCenter);
  if(active){SDL_SetRenderDrawColor(renderer_,255,255,255,255);SDL_RenderRect(renderer_,&button);}
  if(i>=13&&i<=16&&!savedGroups_[i-13].empty()){SDL_SetRenderDrawColor(renderer_,120,220,160,255);SDL_RenderRect(renderer_,&button);}
 }
 if(selectedBuildingId_>=0){
  for(const auto&building:buildings_.buildings())if(building.id==selectedBuildingId_&&building.team==0&&building.hp>0){
   const float panelX=float(std::max(8,w-202));SDL_SetRenderDrawColor(renderer_,22,28,39,245);SDL_FRect panel{panelX,8,194,150};SDL_RenderFillRect(renderer_,&panel);
   SDL_SetRenderDrawColor(renderer_,120,140,165,255);SDL_RenderRect(renderer_,&panel);
   std::snprintf(text,sizeof(text),"%s  HP %d",buildingName(building.type),building.hp);debugText(renderer_,panelX+8,15,text);
   std::snprintf(text,sizeof(text),"BUILD %d%%  QUEUE %d/8",building.constructionProgress,building.queueCount);debugText(renderer_,panelX+8,29,text,{190,205,220,255});
   SDL_SetRenderDrawColor(renderer_,50,190,85,255);SDL_FRect construction{panelX+8,39,178*std::clamp(building.constructionProgress,0,100)/100.0f,4};SDL_RenderFillRect(renderer_,&construction);
   const int progress=buildings_.productionProgressPercent(building.id);
   std::snprintf(text,sizeof(text),"TRAIN %d%%",std::max(0,progress));debugText(renderer_,panelX+8,46,text,{90,200,235,255});
   SDL_SetRenderDrawColor(renderer_,45,145,205,255);SDL_FRect trainBar{panelX+76,49,110*std::max(0,progress)/100.0f,3};SDL_RenderFillRect(renderer_,&trainBar);
   int row=0;for(UnitRole role:building.productionQueue){
    const SDL_Color color=roleColor(role);SDL_SetRenderDrawColor(renderer_,color.r,color.g,color.b,255);
    SDL_FRect queueRow{panelX+8.0f,float(57+row*12),140.0f,9.0f};SDL_RenderFillRect(renderer_,&queueRow);
    debugText(renderer_,panelX+10,58+row*12,roleName(role),{20,25,30,255});
    debugText(renderer_,panelX+166,58+row*12,"X",{255,100,100,255});
    if(++row>=8)break;
   }
   debugText(renderer_,panelX+8,147,"Tap X to cancel",{210,210,215,255});
   break;
  }
 }
 if(statusTicks_>0&&!statusMessage_.empty()){
  SDL_SetRenderDrawColor(renderer_,20,25,34,225);SDL_FRect status{8,float(h-138),float(std::min(w-16,480)),18};SDL_RenderFillRect(renderer_,&status);
  debugText(renderer_,14,float(h-134),statusMessage_.c_str(),{245,235,180,255});
 }
 SDL_RenderPresent(renderer_);
}
void Game::shutdown(){
 audio_.shutdown();
 sprites_.shutdown();
 if(renderer_){SDL_DestroyRenderer(renderer_);renderer_=nullptr;}
 if(window_){SDL_DestroyWindow(window_);window_=nullptr;}
 SDL_Quit();
}
}
