# PETAL's screen themes: one dict per theme; checked for contrast, then written as C
F = ["bg","panel","line","dim","text","white","hot","on_hot","hot_t","cool","cool_t","cool_d","keyw","keyb","hold","beat","mute"]
H = lambda s: tuple(int(s[i:i+2],16) for i in (1,3,5))
T = [
 ("Graphite", dict(bg="#1E1F21",panel="#2B2D30",line="#3C3F43",dim="#A2A7AD",text="#ECEDEE",white="#FFFFFF",hot="#FF9A45",on_hot="#2A1505",
   hot_t="#4A2D17",cool="#7FC6EE",cool_t="#1C3241",cool_d="#72BCE6",keyw="#DCDEE0",keyb="#2B2D30",hold="#C9601F",beat="#3E3833",mute="#7C8187")),
 ("Slate", dict(bg="#3A3C3F",panel="#46494C",line="#575A5E",dim="#C3C6CA",text="#F4F5F6",white="#FFFFFF",hot="#FFB15C",on_hot="#2C1A06",
   hot_t="#5A4430",cool="#9AD7F2",cool_t="#2F4651",cool_d="#9AD7F2",keyw="#E4E6E8",keyb="#2E3033",hold="#D27225",beat="#4F4B47",mute="#8E9297")),
 ("Paper", dict(bg="#C8CACD",panel="#D9DBDD",line="#A8ABAF",dim="#43474C",text="#121315",white="#FFFFFF",hot="#8A3205",on_hot="#FFFFFF",
   hot_t="#E9CFBE",cool="#1A4F78",cool_t="#B3C7D6",cool_d="#1C557E",keyw="#F3F4F5",keyb="#9A9DA1",hold="#9A3A0A",beat="#B4ACA5",mute="#6E7277")),
 ("Midnight", dict(bg="#121722",panel="#1B2231",line="#2B3549",dim="#93A1B9",text="#E7EDF6",white="#FFFFFF",hot="#FFC54D",on_hot="#2A1E04",
   hot_t="#3F3418",cool="#6AD6A9",cool_t="#163327",cool_d="#5CC79A",keyw="#DDE4EF",keyb="#1B2231",hold="#C98A14",beat="#283145",mute="#6F7C93")),
 ("Petal", dict(bg="#1B1424",panel="#2A1F36",line="#40314E",dim="#A696BA",text="#F6ECF4",white="#FFFFFF",hot="#FF8AB0",on_hot="#2B1020",
   hot_t="#4A243C",cool="#96E2C8",cool_t="#1F3A38",cool_d="#7ED6B8",keyw="#ECE2EC",keyb="#241A2E",hold="#B02268",beat="#603454",mute="#8C7CA0")),
]
def L(c):
    def ch(v):
        v/=255; return v/12.92 if v<=0.03928 else ((v+0.055)/1.055)**2.4
    r,g,b=H(c); return 0.2126*ch(r)+0.7152*ch(g)+0.0722*ch(b)
def C(a,b):
    la,lb=sorted((L(a),L(b)),reverse=True); return (la+0.05)/(lb+0.05)
PAIRS=[("bg","cool"),("text","bg"),("dim","bg"),("hot","bg"),("cool_d","bg"),("text","panel"),("dim","panel"),("on_hot","hot"),("cool_d","cool_t"),("hot","hot_t"),("text","cool_t"),("text","keyb")]
bad=0
for n,t in T:
    for a,b in PAIRS:
        c=C(t[a],t[b])
        if c<4.5: print("LOW %-12s %s on %s: %.2f"%(n,a,b,c)); bad+=1
print("contrast problems:",bad)
if __name__=="__main__" and not bad:
    out=["/* the themes (GLO, page 3, KNOB 2): Graphite (the default), DAW-style greys and light, Midnight, and Petal's own plum and pink; every text colour 4.5:1 or more (WCAG) */",
         "typedef struct { uint16_t %s; } theme_t;"%", ".join(F),
         "#define NTHEMES %d"%len(T),
         "static const char *const THEME_NAME[NTHEMES] = {%s};"%", ".join('"%s"'%n for n,_ in T),
         "static const theme_t THEMES[NTHEMES] = {"]
    for n,t in T:
        out.append("    {%s},   /* %s */"%(", ".join("RGB(%d, %d, %d)"%H(t[f]) for f in F),n))
    out.append("};")
    open("/home/claude/theme/themes.inc","w").write("\n".join(out)+"\n")
    print("written")
