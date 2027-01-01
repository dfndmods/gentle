// Classic: keep the loader idle until the foreground player provides input.
// Ignore held keys inherited from startup, focus switches or the launcher.
typedef struct {bool armed,started;} Activation;
static bool wakeOnInput(Activation *a,bool front,bool held){
    if(a->started)return false;
    if(!front){a->armed=false;return false;}
    if(!held){a->armed=true;return false;}
    if(!a->armed)return false;
    a->started=true;
    return true;
}
