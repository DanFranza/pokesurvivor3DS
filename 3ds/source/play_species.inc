// Evolution progression from the served web rules: level 20/40, two statistical stages.
static int speciesChildren(int id, int16_t* out, int cap) {
    int n=0;
    for(const SpeciesEvo& e:SPECIES_EVOS) if(e.from==id && n<cap) {
        int di=dexIndexOf(e.to);if(di>=0&&sprHas(e.to))out[n++]=e.to;
    }
    return n;
}
static int speciesParent(int id) {
    for(const SpeciesEvo& e:SPECIES_EVOS)if(e.to==id&&dexIndexOf(e.from)>=0&&sprHas(e.from))return e.from;
    return 0;
}
struct SpeciesStats { MonStat m; float hp; };
static SpeciesStats speciesStats(const int16_t* ids,int count,float scale=1,int preferred=0) {
    SpeciesStats r{};
    for(int i=0;i<count;i++) {
        const DexE& d=DEX[dexIndexOf(ids[i])];
        r.hp+=d.hp;r.m.pa+=d.pa;r.m.sa+=d.sa;r.m.df+=d.df;r.m.sd+=d.sd;r.m.spd+=d.spd;
    }
    r.hp=roundf(r.hp/count*scale);r.m.pa*=scale/count;r.m.sa*=scale/count;
    r.m.df*=scale/count;r.m.sd*=scale/count;r.m.spd/=count;
    if(preferred) {
        const DexE& pref=DEX[dexIndexOf(preferred)];
        if(r.m.pa!=r.m.sa && (pref.sa>pref.pa)!=(r.m.sa>r.m.pa)) {float swap=r.m.pa;r.m.pa=r.m.sa;r.m.sa=swap;}
    }
    float* v[5]={&r.m.pa,&r.m.sa,&r.m.df,&r.m.sd,&r.m.spd};
    const NatureE& nat=NATURES[gCur->nature];
    if(nat.up>=0)*v[nat.up]*=1.1f;if(nat.down>=0)*v[nat.down]*=.9f;
    r.m.atk=fmaxf(r.m.pa,r.m.sa);return r;
}
static void speciesApplyStats(SpeciesStats r, bool half=false) {
    if(half) {
        r.hp=roundf((r.hp+P.baseHp)*.5f);
        r.m.pa=(r.m.pa+gCur->ms.pa)*.5f;r.m.sa=(r.m.sa+gCur->ms.sa)*.5f;
        r.m.df=(r.m.df+gCur->ms.df)*.5f;r.m.sd=(r.m.sd+gCur->ms.sd)*.5f;
        r.m.spd=(r.m.spd+gCur->ms.spd)*.5f;r.m.atk=fmaxf(r.m.pa,r.m.sa);
    }
    float frac=P.hp/fmaxf(1,P.maxHp);
    P.maxHp=fmaxf(1,P.maxHp+r.hp-P.baseHp);P.baseHp=r.hp;
    P.hp=gCur->dead?0:fmaxf(1,roundf(P.maxHp*frac));
    gCur->ms=r.m;P.spd=r.m.spd*.9f;
}
static void speciesBegin() {
    int id=DEX_NUM[P.di],root=id;
    for(int depth=0;depth<5;depth++){int prev=speciesParent(root);if(!prev)break;root=prev;}
    int16_t scratch[8];
    P.evolution.solo=root==id&&speciesChildren(id,scratch,8)==0;
    P.evolution.nstat=1;P.evolution.stat[0]=root;
    int16_t ids[1]={int16_t(root)};
    speciesApplyStats(speciesStats(ids,1,P.evolution.solo?.65f:1,root!=id?id:0));
}
static SpeciesProgress::Plan speciesPlan() {
    if(P.mega>=0||P.powerOn)return {};
    return SpeciesProgress::next(P.evolution,DEX_NUM[P.di],P.level,speciesChildren,speciesParent);
}
static void speciesEffect(bool changed) {
    float radius=changed?320:224;
    for(Enemy& e:gE)if(e.on&&!e.arceus) {
        float dx=e.x-P.x,dy=e.y-P.y,d=sqrtf(dx*dx+dy*dy);
        if(d<1||d>radius)continue;
        float k=750*(.35f+.65f*(1-d/radius))*(changed?1:.6f)*(e.boss||e.legend?.25f:1);
        e.kx+=dx/d*k;e.ky+=dy/d*k;if(!e.boss&&!e.legend)e.stun=fmaxf(e.stun,changed?.7f:.4f);
    }
    P.invuln=fmaxf(P.invuln,changed?1.2f:.4f);
    fxRing(P.x,P.y-8,8,changed?140:90,0xffe890,.8f,5);sfxPlay(changed?SFX_RARE:SFX_LEVEL);
}
static bool speciesChoice(CardSet& cs) {
    using namespace SpeciesProgress;
    for(int i=0;i<2;i++) {
        Plan p=speciesPlan();
        if(p.kind==Plan::None)return false;
        if(p.kind==Plan::Choice) {
            gCur->evoOffer=true;cs.n=1;
            Card& keep=cs.c[0];memset(&keep,0,sizeof keep);keep.kind=3;keep.arg=64;
            snprintf(keep.title,sizeof keep.title,"%s",T("Mantener su aspecto"));
            snprintf(keep.desc,sizeof keep.desc,"%s",T("Conserva su aspecto y obtiene la fuerza de sus evoluciones."));keep.col=0xffd23f;
            for(int j=0;j<p.n;j++) {
                int di=dexIndexOf(p.ids[j]);Card& c=cs.c[cs.n++];memset(&c,0,sizeof c);c.kind=3;c.arg=65+j;
                snprintf(c.title,sizeof c.title,"%s",pname(di));
                snprintf(c.desc,sizeof c.desc,"%s",T("Evolucionar durante esta partida."));c.col=TYPE_RGB[DEX[di].t1];
            }
            return true;
        }
        speciesApplyStats(speciesStats(p.ids,p.n,p.scale,DEX_NUM[P.di]),p.half);
        advance(P.evolution,p);speciesEffect(false);
    }
    return false;
}
static bool speciesChoose(int arg) {
    using namespace SpeciesProgress;
    Plan p=speciesPlan();int pick=arg-65;
    if(!gCur->evoOffer||p.kind!=Plan::Choice||arg<64||pick>=p.n)return false;
    int chosen=pick>=0?p.ids[pick]:0;
    int16_t ids[1]={int16_t(chosen)};
    if(chosen&&P.form>=0){formWear(-1);P.lookForm=-1;}
    speciesApplyStats(speciesStats(chosen?ids:p.ids,chosen?1:p.n),p.half);
    if(chosen)P.di=dexIndexOf(chosen);
    advance(P.evolution,p,chosen);gCur->evoOffer=false;speciesEffect(chosen!=0);
    if(gNP==1)gPS=gCur->pend>0?PS_LEVELUP:PS_RUN;
    return true;
}
