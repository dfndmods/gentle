// Window thread only. Tequila's native F6 handler toggles mouse look and
// releases its one-pixel inset clip synchronously. Leave a free cursor alone.
static bool releasedByPanel,sendingCapture;
static _Atomic int captureStatus;
static bool runnerClipped(HWND w){
    RECT clip,client;
    POINT origin={0,0};
    return GetClipCursor(&clip)&&GetClientRect(w,&client)&&ClientToScreen(w,&origin)&&
        clip.left==origin.x+1&&clip.top==origin.y+1&&
        clip.right==origin.x+client.right-1&&clip.bottom==origin.y+client.bottom-1;
}
static void toggleRunnerMouse(HWND w){
    // This is called by the game's own window thread. No desktop key injection.
    sendingCapture=true;
    SendMessageW(w,WM_KEYDOWN,VK_F6,0x00400001);
    SendMessageW(w,WM_KEYUP,VK_F6,(LPARAM)0xc0400001u);
    sendingCapture=false;
}
static void releaseRunnerMouse(HWND w){
    captureStatus=1;
    if(!GetModuleHandleW(L"tequila_native.dll")||!runnerClipped(w)||GetForegroundWindow()!=w)return;
    toggleRunnerMouse(w);
    releasedByPanel=!runnerClipped(w);
    captureStatus=releasedByPanel?2:3;
}
static void restoreRunnerMouse(HWND w){
    if(!releasedByPanel)return;
    releasedByPanel=false;
    if(!runnerClipped(w))toggleRunnerMouse(w);
}
