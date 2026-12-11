
#include "game.h"
#include "combat.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static Game g;
static int started=0;
static Floor *cur(void){ return (started && g.dungeon.currentFloor>=0) ? dungeon_get_floor(&g.dungeon,g.dungeon.currentFloor+1):NULL; }

int md_start(unsigned int seed){
 if(started){dungeon_free(&g.dungeon); started=0;}
 memset(&g,0,sizeof(g));
 if(!dungeon_init(&g.dungeon,seed?seed:1) || !dungeon_generate_floor(&g.dungeon,1)) return 0;
 Floor *f=dungeon_get_floor(&g.dungeon,1);
 if(!f || player_init(&g.player,"Wanderer",f->startPosition.x,f->startPosition.y)!=RESULT_OK) return 0;
 f->isVisited=true; g.dungeon.currentFloor=0; g.turn=1; started=1;
 map_update_visibility(f,g.player.pos,VIEW_RADIUS); return 1;
}
void md_free(void){if(started)dungeon_free(&g.dungeon);started=0;}
int md_action(int a){
 Floor *f=cur(); if(!f)return 0;
 int nx=g.player.pos.x,ny=g.player.pos.y;
 if(a>=1&&a<=4){
  if(a==1) ny--;
  if(a==2) ny++;
  if(a==3) nx--;
  if(a==4) nx++;
  Monster *m=monster_at(f->monsters,f->monsterCount,nx,ny);
  if(m){combat_attack(m,g.player.strength);if(!m->alive)player_add_experience(&g.player,combat_reward_exp(m));}
  else if(map_is_walkable(f,nx,ny)){g.player.pos.x=nx;g.player.pos.y=ny;map_update_visibility(f,g.player.pos,VIEW_RADIUS);}
  else return 0;
 } else if(a==5){
  Chest *c=NULL; for(int i=0;i<f->chestCount;i++)if(f->chests[i].pos.x==nx&&f->chests[i].pos.y==ny){c=&f->chests[i];break;}
  Tile *t=map_tile_at(f,nx,ny);
  if(c&&!c->isOpened){if(chest_open(c,&g.player)!=RESULT_OK)return 0;}
  else if(t&&t->type==TILE_STAIRS_DOWN){
   int n=f->floorNumber+1; f->isVisited=true;
   if(!dungeon_generate_floor(&g.dungeon,n))return 0;
   f=dungeon_get_floor(&g.dungeon,n);g.dungeon.currentFloor=n-1;f->isVisited=true;
   g.player.pos=f->stairsUp;map_update_visibility(f,g.player.pos,VIEW_RADIUS);
  } else if(t&&t->type==TILE_STAIRS_UP){
   if(!dungeon_go_up(&g.dungeon)) return 0;
   f=cur();
   g.player.pos=f->stairsDown;
   map_update_visibility(f,g.player.pos,VIEW_RADIUS);
  } else if(t&&t->type==TILE_LIFT){return 0;} else return 0;
 } else return 0;
 g.turn++; f=cur();
 combat_monster_phase(f->monsters,f->monsterCount,f,g.player.pos.x,g.player.pos.y,g.player.defense,&g.player.health);
 return 1;
}
int md_equip(int index,int action){
 if(!started||index<0||index>=g.player.inventory.itemCount)return 0;
 Item *it=&g.player.inventory.items[index]; int id=it->id;
 if(action==1)return equipment_equip(&g.player,id)==RESULT_OK;
 if(action==2)return item_use(&g.player,id)==RESULT_OK;
 if(action==3)return inventory_remove_item(&g.player.inventory,id,1)==RESULT_OK;
 return 0;
}
int md_unequip(int slot){return equipment_unequip(&g.player,(EquipmentSlot)slot)==RESULT_OK;}
int md_lift(int floorNo){
 if(!started)return 0;
 Floor *f=cur(); if(!f||!f->hasLift)return 0;
 if(dungeon_take_lift(&g.dungeon,floorNo)){
  f=cur();g.player.pos=f->liftPosition;map_update_visibility(f,g.player.pos,VIEW_RADIUS);
  g.turn++;combat_monster_phase(f->monsters,f->monsterCount,f,g.player.pos.x,g.player.pos.y,g.player.defense,&g.player.health);
  return 1;
 }
 return 0;
}
const char* md_snapshot(void){
 static char b[50000]; int p=0; Floor*f=cur(); if(!f)return "{}";
 p+=sprintf(b+p,"{\"floor\":%d,\"turn\":%u,\"x\":%d,\"y\":%d,\"hp\":%d,\"maxhp\":%d,\"level\":%d,\"exp\":%d,\"strength\":%d,\"defense\":%d,\"agility\":%d,\"crit\":%.3f,\"width\":%d,\"height\":%d,\"tile\":%d,\"tiles\":[",f->floorNumber,g.turn,g.player.pos.x,g.player.pos.y,g.player.health,g.player.maxHealth,g.player.level,g.player.experience,g.player.strength,g.player.defense,g.player.agility,g.player.critChance,f->width,f->height,map_tile_at(f,g.player.pos.x,g.player.pos.y)->type);
 for(int y=0;y<f->height;y++)for(int x=0;x<f->width;x++){Tile*t=map_tile_at(f,x,y);int v=t->type;if(!t->explored)v=-1;else if(!t->visible)v+=10;p+=sprintf(b+p,"%s%d",y||x?",":"",v);}
 p+=sprintf(b+p,"],\"monsters\":[");
 int first=1;for(int i=0;i<f->monsterCount;i++){Monster*m=&f->monsters[i];if(!m->alive)continue;p+=sprintf(b+p,"%s{\"x\":%d,\"y\":%d,\"hp\":%d,\"maxhp\":%d,\"type\":%d,\"name\":\"%s\",\"boss\":%d}",first?"":",",m->x,m->y,m->hp,m->maxhp,m->type,m->name,m->boss);first=0;}
 p+=sprintf(b+p,"],\"chests\":[");first=1;
 for(int i=0;i<f->chestCount;i++){Chest*c=&f->chests[i];p+=sprintf(b+p,"%s{\"x\":%d,\"y\":%d,\"opened\":%s}",first?"":",",c->pos.x,c->pos.y,c->isOpened?"true":"false");first=0;}
 p+=sprintf(b+p,"],\"inventory\":[");first=1;
 for(int i=0;i<g.player.inventory.itemCount;i++){Item*it=&g.player.inventory.items[i];p+=sprintf(b+p,"%s{\"name\":\"%s\",\"type\":%d,\"rarity\":%d,\"qty\":%d,\"dmg\":%d,\"def\":%d,\"hp\":%d,\"agi\":%d,\"id\":%d}",first?"":",",it->name,it->type,it->rarity,it->quantity,it->damageBonus,it->defenseBonus,it->healthBonus,it->agilityBonus,it->id);first=0;}
 p+=sprintf(b+p,"],\"equipment\":[");
 for(int i=0;i<SLOT_COUNT;i++){if(i)p+=sprintf(b+p,",");if(g.player.equipment.hasItem[i])p+=sprintf(b+p,"\"%s\"",g.player.equipment.slots[i].name);else p+=sprintf(b+p,"null");}
 p+=sprintf(b+p,"],\"floors\":[");
 for(int i=0;i<g.dungeon.floorCount;i++){Floor*q=&g.dungeon.floors[i];p+=sprintf(b+p,"%s{\"n\":%d,\"visited\":%s,\"lift\":%s}",i?",":"",q->floorNumber,q->isVisited?"true":"false",q->hasLift?"true":"false");}
 p+=sprintf(b+p,"]}");return b;
}
