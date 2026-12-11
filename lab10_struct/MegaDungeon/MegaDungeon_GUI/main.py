import sys
import tkinter as tk
from tkinter import ttk, messagebox, simpledialog
from PIL import Image, ImageTk, ImageDraw
import ctypes, json, os, random, math

BASE=os.path.dirname(os.path.abspath(__file__))
LIB_NAME="megadungeon.dll" if sys.platform=="win32" else "libmegadungeon.so"
lib=ctypes.CDLL(os.path.join(BASE,LIB_NAME))
lib.md_start.argtypes=[ctypes.c_uint]; lib.md_start.restype=ctypes.c_int
lib.md_action.argtypes=[ctypes.c_int]; lib.md_action.restype=ctypes.c_int
lib.md_snapshot.restype=ctypes.c_char_p
lib.md_equip.argtypes=[ctypes.c_int,ctypes.c_int];lib.md_equip.restype=ctypes.c_int
lib.md_unequip.argtypes=[ctypes.c_int];lib.md_unequip.restype=ctypes.c_int
lib.md_lift.argtypes=[ctypes.c_int];lib.md_lift.restype=ctypes.c_int

CELL=22
W,H=50,30
BG="#0b1018"; PANEL="#121b27"; PANEL2="#182535"; GOLD="#e8b96c"; TEXT="#e9e3d6"; MUTED="#8493a5"; BLUE="#75b9ed"; RED="#d66b68"

class MegaDungeon:
 def __init__(self,root):
  self.root=root; root.title("MEGADUNGEON  •  DESCENT");root.geometry("1450x850");root.minsize(1180,740);root.configure(bg=BG)
  self.data={};self.images={};self.menu=True;self.message="Путь вниз начинается здесь."
  self.load_assets();self.style();self.show_menu()
 def style(self):
  s=ttk.Style();s.theme_use("clam");s.configure("TButton",background=PANEL2,foreground=TEXT,font=("Segoe UI",10),padding=9,borderwidth=0)
  s.map("TButton",background=[("active","#29405a")]);s.configure("TLabel",background=PANEL,foreground=TEXT,font=("Segoe UI",10))
  s.configure("Horizontal.TProgressbar",troughcolor="#283443",background="#bd665e",bordercolor="#283443",lightcolor="#bd665e",darkcolor="#bd665e")
 def load_assets(self):
  im=Image.open(os.path.join(BASE,"assets.png")).convert("RGBA"); w,h=im.size
  names=["floor","wall","door","stairs","grate","chest","loot","lift","player","skeleton","goblin","orc","slime","boss","potion","gold"]
  for i,n in enumerate(names):
   x=(i%4)*w//4;y=(i//4)*h//4
   tile=im.crop((x,y,x+w//4,y+h//4))
   # retain dark transparent backdrop, scale art cleanly
   self.images[n]=ImageTk.PhotoImage(tile.resize((CELL,CELL),Image.Resampling.NEAREST))
  self.menu_images={}
  for n in ("player","skeleton","boss"):
   i=names.index(n);x=(i%4)*w//4;y=(i//4)*h//4
   tile=im.crop((x,y,x+w//4,y+h//4)).resize((230,230),Image.Resampling.NEAREST)
   self.menu_images[n]=ImageTk.PhotoImage(tile)
 def clear(self):
  for w in self.root.winfo_children():w.destroy()
 def show_menu(self):
  self.clear(); self.menu=True
  outer=tk.Frame(self.root,bg=BG);outer.pack(fill="both",expand=True)
  art=tk.Canvas(outer,bg="#0b1018",highlightthickness=0);art.pack(fill="both",expand=True)
  art.create_rectangle(0,0,1450,850,fill="#0b1018",outline="")
  # atmospheric layered silhouettes
  for i in range(12):
   x=i*140-60; art.create_polygon(x,600,x+100,330+random.randint(-40,80),x+240,600,fill="#111c29",outline="")
  art.create_text(110,125,text="MEGA",anchor="w",fill=GOLD,font=("Georgia",28,"bold"))
  art.create_text(108,210,text="DUNGEON",anchor="w",fill=TEXT,font=("Georgia",72,"bold"))
  art.create_text(114,270,text="DESCENT  /  A PROCEDURAL ROGUELIKE",anchor="w",fill="#8da0b4",font=("Segoe UI",11,"bold"))
  art.create_line(115,305,515,305,fill="#4b5969",width=1)
  art.create_text(115,345,text="Подземелье не заканчивается.\nКаждый спуск — новый этаж.\nКаждый шаг может стать последним.",anchor="nw",fill="#c2cbd4",font=("Segoe UI",15))
  btn=tk.Button(outer,text="НАЧАТЬ ПОГРУЖЕНИЕ   →",command=self.new_game,bg="#b77c43",fg="#10151b",activebackground="#e3ae6d",activeforeground="#10151b",font=("Segoe UI",12,"bold"),relief="flat",padx=24,pady=14,cursor="hand2")
  art.create_window(310,540,window=btn)
  art.create_text(115,795,text="W A S D  ДВИЖЕНИЕ     E  ДЕЙСТВИЕ     I  ИНВЕНТАРЬ     C  ХАРАКТЕРИСТИКИ",anchor="w",fill="#627386",font=("Segoe UI",9))
  # decorative character art
  art.create_image(1050,510,image=self.images["player"])
  art.create_image(890,575,image=self.images["skeleton"])
  art.create_image(1200,600,image=self.images["boss"])
 def new_game(self):
  if not lib.md_start(random.randrange(1,2**31)):messagebox.showerror("Ошибка","Не удалось создать подземелье.");return
  self.menu=False;self.build_game();self.refresh()
 def build_game(self):
  self.clear();self.root.bind("<KeyPress>",self.key)
  top=tk.Frame(self.root,bg="#0d141e",height=62);top.pack(fill="x");top.pack_propagate(False)
  tk.Label(top,text="✦  MEGADUNGEON",bg="#0d141e",fg=GOLD,font=("Georgia",18,"bold")).pack(side="left",padx=22)
  self.floorlabel=tk.Label(top,text="ЭТАЖ 01",bg="#0d141e",fg=TEXT,font=("Segoe UI",12,"bold"));self.floorlabel.pack(side="left",padx=35)
  self.turnlabel=tk.Label(top,text="ХОД 0001",bg="#0d141e",fg=MUTED,font=("Consolas",10));self.turnlabel.pack(side="right",padx=25)
  body=tk.Frame(self.root,bg=BG);body.pack(fill="both",expand=True,padx=16,pady=14)
  left=tk.Frame(body,bg="#070b11",highlightbackground="#293747",highlightthickness=1);left.pack(side="left",fill="both",expand=True)
  self.canvas=tk.Canvas(left,width=W*CELL,height=H*CELL,bg="#080d14",highlightthickness=0);self.canvas.pack(expand=True,padx=8,pady=8)
  side=tk.Frame(body,bg=PANEL,width=270);side.pack(side="right",fill="y",padx=(14,0));side.pack_propagate(False)
  self.side=side
  self.section(side,"ПЕРСОНАЖ")
  self.name=tk.Label(side,text="THE WANDERER",bg=PANEL,fg=GOLD,font=("Segoe UI",10,"bold"));self.name.pack(anchor="w",padx=18,pady=(8,2))
  self.hptext=tk.Label(side,text="",bg=PANEL,fg=TEXT,font=("Segoe UI",10));self.hptext.pack(anchor="w",padx=18)
  self.hpbar=ttk.Progressbar(side,maximum=100,length=230);self.hpbar.pack(padx=18,pady=(6,10))
  self.stats=tk.Label(side,text="",bg=PANEL,fg="#b3c0cd",justify="left",font=("Consolas",10));self.stats.pack(anchor="w",padx=18,pady=4)
  self.section(side,"СНАРЯЖЕНИЕ")
  self.gear=tk.Label(side,text="",bg=PANEL,fg="#aebdcb",justify="left",font=("Segoe UI",9));self.gear.pack(anchor="w",padx=18,pady=8)
  self.section(side,"УПРАВЛЕНИЕ")
  for label,cmd in [("ИНВЕНТАРЬ   [I]",self.inventory),("КАРТА ЭТАЖЕЙ   [M]",self.floor_map),("ХАРАКТЕРИСТИКИ   [C]",self.character),("В ГЛАВНОЕ МЕНЮ   [Esc]",self.back_menu)]:
   ttk.Button(side,text=label,command=cmd).pack(fill="x",padx=14,pady=3)
  self.logtitle=tk.Label(side,text="ЖУРНАЛ ПРИКЛЮЧЕНИЯ",bg=PANEL,fg=GOLD,font=("Segoe UI",9,"bold"));self.logtitle.pack(anchor="w",padx=18,pady=(15,5))
  self.log=tk.Label(side,text=self.message,bg=PANEL,fg=MUTED,justify="left",wraplength=230,font=("Segoe UI",9));self.log.pack(anchor="w",padx=18)
  bottom=tk.Frame(self.root,bg="#0d141e",height=54);bottom.pack(fill="x",side="bottom");bottom.pack_propagate(False)
  tk.Label(bottom,text="WASD / ↑↓←→  движение     E  взаимодействие     I  инвентарь     C  статус     M  этажи",bg="#0d141e",fg="#8798aa",font=("Segoe UI",9)).pack(side="left",padx=20,pady=15)
  tk.Label(bottom,text="MEGA DUNGEON  •  BUILD 01",bg="#0d141e",fg="#526274",font=("Consolas",9)).pack(side="right",padx=20)
 def section(self,parent,text):
  tk.Label(parent,text=text,bg=PANEL2,fg="#8197ac",font=("Segoe UI",8,"bold"),anchor="w",padx=16,pady=7).pack(fill="x",pady=(12,0))
 def snapshot(self):return json.loads(lib.md_snapshot().decode())
 def refresh(self):
  self.data=self.snapshot();d=self.data
  self.floorlabel.config(text=f"ЭТАЖ  {d['floor']:02d}");self.turnlabel.config(text=f"ХОД  {d['turn']:04d}")
  self.hptext.config(text=f"ЗДОРОВЬЕ     {d['hp']} / {d['maxhp']}")
  self.hpbar["value"]=100*d["hp"]/max(1,d["maxhp"])
  self.stats.config(text=f"УРОВЕНЬ       {d['level']}\nОПЫТ           {d['exp']}\nСИЛА             {d['strength']}\nЗАЩИТА         {d['defense']}\nЛОВКОСТЬ     {d['agility']}\nКРИТ. ШАНС   {d['crit']*100:.0f}%")
  slots=["Оружие","Броня","Шлем","Щит","Аксессуар"]
  self.gear.config(text="\n".join(f"{slots[i]:12} {v or '—'}" for i,v in enumerate(d["equipment"])))
  self.draw_map()
  self.log.config(text=self.message)
  if d["hp"]<=0:
   messagebox.showinfo("Путешествие окончено","Вы пали в глубинах MegaDungeon.");lib.md_free();self.show_menu()
 def draw_map(self):
  c=self.canvas;c.delete("all");d=self.data;tiles=d["tiles"]
  for y in range(H):
   for x in range(W):
    v=tiles[y*W+x];px=x*CELL;py=y*CELL
    if v<0: c.create_rectangle(px,py,px+CELL,py+CELL,fill="#05080d",outline="#080c12");continue
    hidden=v>=10
    t=v-10 if hidden else v
    name={0:"wall",1:"floor",2:"door",3:"stairs",4:"stairs",5:"lift"}.get(t,"floor")
    c.create_image(px+CELL/2,py+CELL/2,image=self.images[name])
    if hidden:c.create_rectangle(px,py,px+CELL,py+CELL,fill="#080d16",outline="",stipple="gray50")
    else:c.create_rectangle(px,py,px+CELL,py+CELL,outline="#0b1018",width=1)
  # chests and monsters only in explored / visible region
  for chest in d["chests"]:
   x,y=chest["x"],chest["y"];v=tiles[y*W+x]
   if v>=0 and v<10 and not chest["opened"]:c.create_image(x*CELL+CELL/2,y*CELL+CELL/2,image=self.images["chest"])
  mons=d["monsters"]
  for m in mons:
   x,y=m["x"],m["y"];v=tiles[y*W+x]
   if v<0 or v>=10:continue
   img="boss" if m["boss"] else ["skeleton","goblin","orc","slime","boss"][m["type"]]
   c.create_image(x*CELL+CELL/2,y*CELL+CELL/2,image=self.images[img])
   c.create_rectangle(x*CELL+2,y*CELL+2,x*CELL+CELL-2,y*CELL+5,fill="#291a20",outline="")
   c.create_rectangle(x*CELL+2,y*CELL+2,x*CELL+2+(CELL-4)*m["hp"]/max(1,m["maxhp"]),y*CELL+5,fill="#d65e5e",outline="")
  x,y=d["x"],d["y"];c.create_image(x*CELL+CELL/2,y*CELL+CELL/2,image=self.images["player"])
  c.create_rectangle(0,0,W*CELL,H*CELL,outline="#253547",width=2)
 def key(self,e):
  k=e.keysym.lower()
  if k in ("w","up"):self.act(1)
  elif k in ("s","down"):self.act(2)
  elif k in ("a","left"):self.act(3)
  elif k in ("d","right"):self.act(4)
  elif k in ("e","space"):self.act(5)
  elif k=="i":self.inventory()
  elif k=="c":self.character()
  elif k=="m":self.floor_map()
  elif k=="escape":self.back_menu()
 def act(self,a):
  if a==5 and self.data.get("tile")==5:
   options=[f["n"] for f in self.data["floors"] if f["visited"] and f["lift"] and f["n"]!=self.data["floor"]]
   if not options:
    self.message="Лифт активен, но других посещённых лифтовых этажей пока нет.";self.refresh();return
   target=simpledialog.askinteger("Лифт","Выберите посещённый этаж: "+", ".join(map(str,options)),parent=self.root,minvalue=min(options),maxvalue=max(options))
   if target is None:return
   ok=lib.md_lift(target)
   self.message=f"Лифт доставил вас на этаж {target}." if ok else "Переход на этот этаж невозможен."
   self.refresh();return
  if lib.md_action(a):
   self.message={1:"Вы двинулись в темноту.",2:"Вы сделали шаг.",3:"Вы исследуете подземелье.",4:"Вы продвигаетесь вперёд.",5:"Действие выполнено."}.get(a,"")
  else:self.message="Здесь нельзя пройти или нечего использовать."
  self.refresh()
 def inventory(self):
  d=self.snapshot();win=tk.Toplevel(self.root);win.title("Инвентарь");win.configure(bg=PANEL);win.geometry("570x520")
  tk.Label(win,text="ИНВЕНТАРЬ",bg=PANEL,fg=GOLD,font=("Georgia",20,"bold")).pack(anchor="w",padx=22,pady=16)
  slots=["Оружие","Броня","Шлем","Щит","Аксессуар"]
  eq=tk.Frame(win,bg=PANEL);eq.pack(fill="x",padx=18,pady=(0,10))
  for j,label in enumerate(slots):
   if d["equipment"][j]:
    tk.Button(eq,text=f"Снять {label}",command=lambda k=j:self.unequip_slot(k,win),bg="#354454",fg=TEXT,relief="flat",font=("Segoe UI",8)).pack(side="left",padx=2)
  if not d["inventory"]:tk.Label(win,text="Пока ничего нет. Ищи сундуки.",bg=PANEL,fg=MUTED).pack(padx=20,pady=20)
  for i,it in enumerate(d["inventory"]):
   row=tk.Frame(win,bg=PANEL2);row.pack(fill="x",padx=18,pady=4)
   rar=["Обычный","Необычный","Редкий","Эпический","Легендарный"][it["rarity"]]
   tk.Label(row,text=f"{it['name']}  ×{it['qty']}\n{rar}  ·  "+self.item_desc(it),bg=PANEL2,fg=TEXT,justify="left",font=("Segoe UI",10)).pack(side="left",padx=12,pady=8)
   actions=tk.Frame(row,bg=PANEL2);actions.pack(side="right",padx=8)
   if it["type"]<5:
    tk.Button(actions,text="Надеть",command=lambda j=i:self.item_action(j,1,win),bg="#29465a",fg=TEXT,relief="flat").pack(pady=2)
   if it["type"]==5:tk.Button(actions,text="Использовать",command=lambda j=i:self.item_action(j,2,win),bg="#29465a",fg=TEXT,relief="flat").pack(pady=2)
   tk.Button(actions,text="Выбросить",command=lambda j=i:self.item_action(j,3,win),bg="#452b31",fg=TEXT,relief="flat").pack(pady=2)
  ttk.Button(win,text="Закрыть",command=win.destroy).pack(pady=15)
 def item_desc(self,it):
  bits=[]
  for key,lab in [("dmg","урон"),("def","защита"),("hp","здоровье"),("agi","ловкость")]:
   if it[key]:bits.append(f"+{it[key]} {lab}")
  return ", ".join(bits) or "предмет"
 def item_action(self,i,a,win):
  if lib.md_equip(i,a):self.message="Предмет успешно обработан."
  else:self.message="Это действие недоступно для выбранного предмета."
  win.destroy();self.refresh()
 def unequip_slot(self,slot,win):
  if lib.md_unequip(slot):self.message="Экипировка снята и возвращена в инвентарь."
  else:self.message="Не удалось снять предмет: проверьте свободное место."
  win.destroy();self.refresh()
 def character(self):
  d=self.snapshot();win=tk.Toplevel(self.root);win.title("Характеристики");win.configure(bg=PANEL);win.geometry("400x390")
  tk.Label(win,text="ПУТНИК",bg=PANEL,fg=GOLD,font=("Georgia",20,"bold")).pack(pady=18)
  for line in [f"Уровень: {d['level']}",f"Опыт: {d['exp']}",f"Здоровье: {d['hp']} / {d['maxhp']}",f"Сила: {d['strength']}",f"Защита: {d['defense']}",f"Ловкость: {d['agility']}",f"Шанс критического удара: {d['crit']*100:.0f}%",f"Текущий этаж: {d['floor']}",f"Ход: {d['turn']}"]:
   tk.Label(win,text=line,bg=PANEL,fg=TEXT,font=("Segoe UI",11)).pack(anchor="w",padx=55,pady=4)
  ttk.Button(win,text="Закрыть",command=win.destroy).pack(pady=18)
 def floor_map(self):
  d=self.snapshot();win=tk.Toplevel(self.root);win.title("Карта подземелья");win.configure(bg=PANEL);win.geometry("400x500")
  tk.Label(win,text="ПУТЬ В ГЛУБИНУ",bg=PANEL,fg=GOLD,font=("Georgia",18,"bold")).pack(pady=16)
  for f in d["floors"]:
   state="ТЕКУЩИЙ" if f["n"]==d["floor"] else ("ПОСЕЩЁН" if f["visited"] else "НЕ ИССЛЕДОВАН")
   tk.Label(win,text=f"Этаж {f['n']:02d}     {state}"+("    ◈ ЛИФТ" if f["lift"] else ""),bg=PANEL2 if f["n"]==d["floor"] else PANEL,fg=GOLD if f["n"]==d["floor"] else MUTED,font=("Segoe UI",10),anchor="w",padx=14,pady=8).pack(fill="x",padx=18,pady=2)
  ttk.Button(win,text="Закрыть",command=win.destroy).pack(pady=15)
 def back_menu(self):
  if messagebox.askyesno("Вернуться?","Текущий забег будет завершён. Вернуться в меню?"):
   lib.md_free();self.show_menu()

if __name__=="__main__":
 root=tk.Tk();app=MegaDungeon(root);root.mainloop()
