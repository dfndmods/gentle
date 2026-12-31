// Descriptions are indexed by setting, independent of page layout.
static const char *panelHelp(void){
    static const char *const descriptions[OPTCOUNT]={
        [UI_SIZE]="Scale the standard HUD. Hidden mode previews this size here only.",
        [MIN_SIZE]="Scale the minimal HUD independently of the standard HUD.",
        [HUD_STYLE]="Standard shows details. Minimal uses slim bars. Hidden hides gameplay alerts.",
        [ALPHA]="Higher transparency makes the gameplay HUD more see-through.",
        [XPOS]="Move all gauges horizontally from the left edge.",
        [BASE]="Set the lower edge of the gauge stack. Larger values move it down.",
        [FADE]="How long movement feedback stays visible, including the fade.",
        [PREVIEW]="Choose the sample gauge shown while adjusting the display.",
        [BOOT]="Start Gentle enabled. The plugin power shortcut always works.",
        [WALK_ON]="Apply walking pressure on foot, including while crouched.",
        [WALKDEF]="Set the pace restored by the reset shortcut.",
        [SPRINT_PACE]="Hold Sprint and scroll. 1-75% fast walk, 76-100% run. Sprint + reset restores 100%.",
        [SWIM_MODE]="Choose how sprint maps underwater. Q and Space keep their normal roles.",
        [GLOBAL_Z]="Share one assist toggle across activities. Steering stays independent.",
        [DEFAULT_ON]="Resume restores your last toggle choices. Steering always remembers.",
        [WHEEL]="Change walk and drive pressure per notch. Zero disables wheel adjustment.",
        [STEP]="Shared change per key press for movement and trigger pressure.",
        [MIDDLE]="Enable the walk and drive reset shortcut. Dual trigger swap still works.",
        [DRIVE_ON]="Limit throttle and braking in vehicles. Hold bypass for full pressure.",
        [GAS_LO]="Drag both acceleration limits. Enter switches ends. Set both to 100 for full power.",
        [STOP_LO]="Drag both braking limits. Enter switches ends. Set both to 100 for full braking.",
        [GASDEF]="Reset shortcut position on the acceleration and braking ranges.",
        [ASSIST]="Temporarily raise low throttle to help the engine start.",
        [NAV_WHEEL]="Use the wheel in the radio menu or also in supported shops.",
        [SIGNALS]="Tap Q or E as driver. Hold E then Q to swap. Set a custom pair under Keys.",
        [STEER_ON]="Allow the steering shortcut in vehicles. Your steering preference is retained.",
        [STEERDEF]="Initial steering on a tap. Hold to reach full lock.",
        [CURVE]="Shape the transition from a fine adjustment to full steering.",
        [TAP]="How long steering holds its starting strength before ramping up.",
        [RISE]="Time from the end of the tap window to full lock.",
        [FALL]="Time to return to centre after releasing a direction.",
        [INCR]="Amount added or removed by each steering adjustment.",
        [GYM_ON]="Enable gradual trigger release for weight equipment.",
        [G_AUTO]="Check game signals when both mouse buttons are first held together.",
        [G_LEVEL]="Lower values release weights more slowly. 100% releases immediately.",
        [G_STEP]="Adjust gym release speed per wheel notch.",
        [G_SMOOTH]="Ease the start and end of the release.",
        [G_MANUAL]="Arm Gym for the next lift. On equipment, hold both buttons and tap Assists.",
        [SPORT_ON]="Press the pool key to start or exit. Shift plus that key starts golf.",
        [P_AIM]="Scroll while aiming to change mouse sensitivity.",
        [P_FLOOR]="Minimum stick response. Increase only if small movements do nothing.",
        [P_SPIN]="Hold the spin key and move the mouse. Reset recentres the spin.",
        [P_PLACE]="Tap Shift, then use WASD to place the ball. Right-click to aim.",
        [P_KEYS]="Hold right-click to aim in pool. Release to walk. Golf uses normal mouse aim.",
        [P_INV]="Reverse the vertical direction of mouse aim.",
        [C_ENABLE]="Use forward to pedal and hold bypass to sprint.",
        [K_ENABLE]="Use W to paddle, S to reverse and A/D to steer.",
        [K_GEAR]="Scroll to select four paddle speeds. Middle-click resets to Normal.",
        [K_SHIFT]="Shift + W for Fastest, Ctrl + A/D to strafe. Swap the two if preferred.",
        [K_INTERVAL]="Fastest tap interval. Fast uses 2.75 times this interval.",
        [C_SPEED]="Pedal strength while holding forward.",
        [C_STEP]="Adjust cycle speed per wheel notch.",
        [C_RIDE]="Override detection for this ride only. Dismount to clear.",
        [C_SPRINT]="Select the controller button sent when sprinting.",
        [C_JUMP]="Choose the controller action for the bicycle jump key.",
        [C_BRAKE_MODE]="Select which trigger the dedicated bicycle brake applies.",
        [IDLE_MODE]="Hold while stationary to rest. Tap again to shuffle. Move to exit.",
        [IDLE_STAND]="Choose the starting pose for standing rests.",
        [IDLE_WALL]="Choose wall lean variations or disable wall leans.",
        [IDLE_CAR]="Choose car leans. Leave room between you and the vehicle.",
        [IDLE_LEDGE]="Choose seated poses for suitable ledges.",
        [IDLE_RAIL]="Allow railing poses near supported surfaces.",
        [IDLE_ORDER]="Choose random variations or cycle in order.",
        [IDLE_PROPS]="Include optional poses that use props.",
        [PRESS_ON]="Hold RT or LT pressure and scroll. Hold both for independent pressures.",
        [PRESS_HOLD]="How long a press takes to become trigger pressure instead of a tap.",
        [PRESS_STEP]="Pressure change per notch. Reset swaps the wheel target when holding both.",
        [G_WHEEL]="Off also permits vertical mouse adjustment. Camera movement stays free."
    };
    if(page!=7)return descriptions[fieldAt(row)];
    int k=bindValue(row);
    if(!bindOK(row,k))return "Duplicate or reserved key. Rebind this action or restore its default.";
    if(k>=112&&k<=123)return "Function keys may also trigger runner shortcuts. Check your runner bindings.";
    if(row==UI_MENU)return "Default shortcut is Ctrl+Shift+M. Choose a key that your runner leaves free.";
    if(row==BYPASS)return "Hold to adjust Sprint on foot or bypass vehicle pressure limits.";
    if(row==POWER_BIND)return "Disable all assists and release temporary inputs. Press again to restore.";
    if(row==SIG_LEFT||row==SIG_RIGHT)return "Assign both indicator keys to replace Q and E. Avoid runner shortcuts.";
    if(row==POOL_BIND)return "Tap for pool. Right-click to aim. Tap Shift, then WASD to place. Tap again to exit.";
    if(row==RT_BIND||row==LT_BIND)return "Hold both for separate pressures. Reset swaps the wheel target.";
    if(shared(row))return "The walk, drive and right trigger actions can share the same key.";
    return "Select to rebind. Gold arrows restore individual defaults.";
}
