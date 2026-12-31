// GTA VI 1.0.2.1 control identifiers. Use only on the script tick.
// Read vehicle and movement axes. Only a responding signed axis is eligible.
static const uint32_t kayakActions[]={0x8A81C00Cu,0xFDA83190u};
static uint64_t kayakGet,kayakSet;
static bool actionChecked;
static int kayakReadAxis(int i){
    if(!kayakGet)return -9999;
    vise_native_ctx_v1 c={.size=sizeof c,.arg_count=2,.args={0,kayakActions[i]}};
    if(h->invoke_native(h->ctx,kayakGet,&c)!=VISE_OK)return -9999;
    float value;
    memcpy(&value,c.returns,sizeof value);
    return isfinite(value)&&fabsf(value)<=1.01f?(int)lroundf(value*1000.f):-9999;
}
static int kayakAxis=-1,kayakSign;
static unsigned kayakRejected;
static void kayakActionTick(uint64_t now,bool enabled,bool fresh){
    static uint64_t last,probe;
    static int candidate,sign;
    if(!actionChecked){
        actionChecked=true;
        resolve("PAD::GET_CONTROL_NORMAL",&kayakGet);
        resolve("PAD::SET_CONTROL_VALUE_NEXT_FRAME",&kayakSet);
    }
    if(fresh||!enabled||now-last>150){
        kayakAxis=-1;candidate=-1;probe=0;
        kayakRejected=0;
    }
    last=now;
    if(!enabled||!kayakSet||!kayakGet)return;
    // Allow the first stick packet through unmodified. Require two samples
    // from the same uninterrupted forward command, never a stale reverse.
    if(fresh)return;
    if(kayakAxis<0){
        if(now<probe)return;
        probe=now+50;
        int found=-1,polarity=0;
        for(int i=0;i<2;i++){
            int v=kayakReadAxis(i);
            if(v!=-9999&&(v>=350||v<=-350)){found=i;polarity=v<0?-1:1;break;}
        }
        if(found<0||found!=candidate||polarity!=sign){
            candidate=found;sign=polarity;return;
        }
        kayakAxis=found;kayakSign=sign;
    }
    float amount=(float)kayakSign;
    uint32_t bits;memcpy(&bits,&amount,sizeof bits);
    vise_native_ctx_v1 c={.size=sizeof c,.arg_count=3,.args={0,kayakActions[kayakAxis],bits}};
    if(h->invoke_native(h->ctx,kayakSet,&c)!=VISE_OK){
        kayakSet=0;note("Gentle Kayak: action unavailable, using stick");return;
    }
    if(!(c.returns[0]&1)&&++kayakRejected>=3){
        kayakSet=0;note("Gentle Kayak: action declined, using stick");
    }
}
