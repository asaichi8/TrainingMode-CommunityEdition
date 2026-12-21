#include "tdrop.h"

// TODO: better/more consistent colors
static GXColor action_colors[] = {
    {40, 40, 40, 180},
    {120, 120, 120, 180},   // turn
    {128, 255, 128, 180},   // dash
    {52, 202, 228, 180},    // shield
    {128, 255, 128, 180},   // slip
    {80, 160, 80, 180},     // fastfall
    {255, 128, 128, 180},   // ledge
};

static char *names[] = {
    "Turn",
    "Dash",
    "Shield",
    "Slip",
    "Fastfall",
    "Ledge",
};

enum menu_options
{
    OPT_POS,
    OPT_RESET,
    OPT_HUD,
    OPT_TIPS,
    OPT_CAM,
    //OPT_INV,
    OPT_SPEED,
    OPT_OVERLAYS,
    OPT_RESETDELAY,
    OPT_ABOUT,
    OPT_EXIT,
};
    
enum reset_mode
{
    OPTRESET_NONE,
    OPTRESET_SAME_SIDE,
    OPTRESET_SWAP,
    OPTRESET_SWAP_ON_SUCCESS,
    OPTRESET_RANDOM,
};

enum reset_pos
{
    OPTPOS_TEETER,
    OPTPOS_STAGE,
    OPTPOS_DASH,
    OPTPOS_DASH_RANDOM,
    OPTPOS_RANDOM,  // Must be last
};

static char *panel_labels[4] = {"Shield Timing", "Ledge Grab", "Fastfall", "Success Rate"};
static char shield_text[24] = "-";
static char ledge_grab_text[24] = "-";
static char fastfall_text[24] = "-";
static char success_rate_text[24] = "-";
static char *panel_info[4] = {shield_text, ledge_grab_text, fastfall_text, success_rate_text};

// Main Menu
static const char *TdropOptions_CamMode[] = {"Normal", "Zoom", "Fixed", "Advanced"};
static const char *TdropOptions_Start[] = {"Teeter", "Stage", "Dash", "Dash (Random)"};
static float TdropOptions_GameSpeeds[] = {1.f, 5.f/6.f, 2.f/3.f, 1.f/2.f, 1.f/4.f};
static const char *TdropOptions_GameSpeedText[] = {"1", "5/6", "2/3", "1/2", "1/4"};
static const char *TdropOptions_Reset[] = {"None", "Same Side", "Swap", "Swap on Success", "Random"};
static const char *TdropOptions_ResetDelay[] = {"Slow", "Normal", "Fast", "Instant"};
static int TdropOptions_ResetDelaySuccess[] = { 120, 60, 30, 1 };
static int TdropOptions_ResetDelayFailure[] = { 60, 20, 1, 1 };

static EventOption TdropOptions_Main[] = {
    {
        .kind = OPTKIND_STRING,
        .value_num = sizeof(TdropOptions_Start) / 4,
        .name = "Starting Position",
        .desc = {"Choose where the fighter is placed ",
                 "after resetting positions."},
        .values = TdropOptions_Start,
        //.OnChange = Tdrop_ToggleStartPosition,
    },
    {
        .kind = OPTKIND_STRING,
        .value_num = sizeof(TdropOptions_Reset) / 4,
        .val = OPTRESET_SAME_SIDE,
        .name = "Reset",
        .desc = {"Change where the fighter gets placed",
                 "after a T-drop attempt."},
        .values = TdropOptions_Reset,
    },
    {
        .kind = OPTKIND_TOGGLE,
        .name = "HUD",
        .desc = {"Toggle visibility of the HUD."},
        .val = 1,
        //.OnChange = Tdrop_ChangeShowHUD,
    },
    {
        .kind = OPTKIND_TOGGLE,
        .name = "Tips",
        .desc = {"Toggle the onscreen display of tips."},
        .val = 1,
        //.OnChange = Tips_Toggle,
    },
    {
        .kind = OPTKIND_STRING,
        .value_num = sizeof(TdropOptions_CamMode) / 4,
        .name = "Camera Mode",
        .desc = {"Adjust the camera's behavior.",
                 "In advanced mode, use C-Stick while holding",
                 "A/B/Y to pan, rotate and zoom, respectively."},
        .values = TdropOptions_CamMode,
        //.OnChange = Tdrop_ChangeCamMode,
    },
    {
        .kind = OPTKIND_STRING,
        .value_num = sizeof(TdropOptions_GameSpeedText) /
                     sizeof(*TdropOptions_GameSpeedText),
        .name = "Game Speed",
        .desc = {"Change how fast the game engine runs."},
        .values = TdropOptions_GameSpeedText,
    },
    {
        .kind = OPTKIND_TOGGLE,
        .name = "Color Overlays",
        .desc = {"Show which state you are in with a color overlay."},
    },
    {
        .kind = OPTKIND_STRING,
        .value_num =
            sizeof(TdropOptions_ResetDelay) / sizeof(*TdropOptions_ResetDelay),
        .val = 1,
        .name = "Reset Delay",
        .desc = {"Change how quickly you can start a new T-drop."},
        .values = TdropOptions_ResetDelay,
    },
    {
        .kind = OPTKIND_INFO,
        .name = "HELP",
        .desc = 
            {"A T-drop is the act of performing a shield pivot on the edge of ",
             "Fountain of Dreams. This is performed by entering the teeter state, ",
             "dashing in the opposite direction, and shielding after two frames. ",
             "While difficult, it can be a flashy tool to quickly grab the ledge."},
    },
    {
        .kind = OPTKIND_FUNC,
        .name = "Exit",
        .desc = {"Return to the Event Selection Screen."},
        .OnSelect = Event_Exit,
    },
};

// static EventOption Tdrop_FrameAdvance = {
//     .kind = OPTKIND_TOGGLE,
//     .name = "Frame Advance",
//     .desc = {"Enable frame advance. Press to advance one",
//              "frame. Hold to advance at normal speed."},
// };

// static Shortcut Tdrop_Shortcuts[] = {
//     {
//         .button_mask = HSD_BUTTON_A,
//         .option = &Tdrop_FrameAdvance,
//     }
// };

// static ShortcutList Tdrop_ShortcutList = {
//     .count = countof(Tdrop_Shortcuts),
//     .list = Tdrop_Shortcuts,
// };

static EventMenu TdropMenu_Main = {
    .name = "T-Drop Training",
    .option_num = sizeof(TdropOptions_Main) / sizeof(EventOption),
    .options = TdropOptions_Main,
    //.shortcuts = &Tdrop_ShortcutList,
};

// Init Function
void Event_Init(GOBJ *gobj)
{
    TdropData *event_data = gobj->userdata;

    // HSD_Update *hsd_update = stc_hsd_update;
    // hsd_update->checkPause = Update_CheckPause;
    // hsd_update->checkAdvance = Update_CheckAdvance;

    // standardize camera
    float *unk_cam = (void *)0x803bcca0;
    stc_stage->fov_r = 0; // no camera rotation
    stc_stage->x28 = 1;   // pan value?
    stc_stage->x2c = 1;   // pan value?
    stc_stage->x30 = 1;   // pan value?
    stc_stage->x34 = 130; // zoom out
    unk_cam[0x40 / 4] = 30;

    // Init hitlog
    // event_data->hitlog_gobj = Ledgedash_HitLogInit();

    // Init Fighter
    Tdrop_FtInit(event_data);

    Tdrop_PlaceOnTeeter();
}
// Think Function
void Event_Think(GOBJ *event)
{
    TdropData *event_data = event->userdata;

    // get fighter data
    GOBJ *hmn = Fighter_GetGObj(0);
    FighterData *hmn_data = hmn->userdata;


    if (hmn_data->input.down & HSD_BUTTON_DPAD_LEFT) {
        event_data->side = -1;
        Tdrop_PlaceOnTeeter();
    } else if (hmn_data->input.down & HSD_BUTTON_DPAD_RIGHT) {
        event_data->side = 1;
        Tdrop_PlaceOnTeeter();
    }

    Tdrop_ResetThink(event_data, hmn);
    // Ledgedash_HUDThink(event_data, hmn_data);
    // Ledgedash_HitLogThink(event_data, hmn);

    // if (LdshOptions_Main[OPT_OVERLAYS].val == 1) {
    //     memset(&hmn_data->color[1], 0, sizeof(ColorOverlay));
    //     memset(&hmn_data->color[0], 0, sizeof(ColorOverlay));

    //     u32 curr_frame = event_data->action_state.timer - 1;
    //     if (curr_frame < 30) {
    //         int action = event_data->action_state.action_log[curr_frame];

    //         GXColor color;
    //         if (action == LDACT_NONE) {
    //             if (hmn_data->hurt.intang_frames.ledge != 0) {
    //                 color = action_colors[LDACT_GALINT];
    //             } else {
    //                 color = (GXColor) {0, 0, 0, 0};
    //             }
    //         } else {
    //             color = action_colors[action];
    //         }

    //         hmn_data->color[1].hex = color;
    //         hmn_data->color[1].color_enable = 1;
    //     }
    // }
}
void Event_Exit(GOBJ *menu)
{
    // end game
    stc_match->state = 3;

    // cleanup
    Match_EndVS();
}

void Event_Update(void)
{
    // if (Pause_CheckStatus(1) != 2) {
    //     float speed = LdshOptions_GameSpeeds[LdshOptions_Main[OPT_SPEED].val];
    //     HSD_SetSpeedEasy(speed);
    // } else {
    //     HSD_SetSpeedEasy(1.0);
    // }
}

// Fighter fuctions
void Tdrop_FtInit(TdropData *event_data)
{
    // create camera box
    CmSubject *cam = CameraSubject_Alloc();
    cam->boundleft_proj = -10;
    cam->boundright_proj = 10;
    cam->boundtop_proj = 10;
    cam->boundbottom_proj = -10;
    cam->boundleft_curr = cam->boundleft_proj;
    cam->boundright_curr = cam->boundright_proj;
    cam->boundtop_curr = cam->boundtop_proj;
    cam->boundbottom_curr = cam->boundbottom_proj;
    event_data->cam = cam;
    event_data->was_successful = false;
    event_data->reset_timer = 0;
    event_data->side = -1; // start on left side
}

void Tdrop_ResetThink(TdropData *event_data, GOBJ *hmn)
{
    FighterData *hmn_data = hmn->userdata;

    int reset_mode = TdropOptions_Main[OPT_RESET].val;

    if (reset_mode == OPTRESET_NONE)
        return;

    if (event_data->reset_timer > 0) {
        event_data->reset_timer--;
        
        if (event_data->reset_timer > 0)
            return;

        int swap = false;
        switch (reset_mode) {
            case OPTRESET_SAME_SIDE:
                break;
            case OPTRESET_SWAP:
                swap = true;
                break;
            case OPTRESET_SWAP_ON_SUCCESS:
                swap = event_data->was_successful;
                break;
            case OPTRESET_RANDOM:
                swap = HSD_Randi(2);
                break;
        }

        if (swap)
            event_data->side = -event_data->side;

        Tdrop_PlaceOnTeeter();
    }
}

// TODO: investigate nicer way of doing this (GetLedgePositions(...) in sweetspot.c/recovery.c?)
int Ledge_Find(int search_dir, float xpos_start, float *ledge_dir)
{
    // get line and vert pointers
    CollLine *collline = *stc_collline;

    // get initial closest
    float xpos_closest;
    if (search_dir == -1) // search left
        xpos_closest = -5000;
    else if (search_dir == 1) // search right
        xpos_closest = 5000;
    else // search both
        xpos_closest = 5000;

    // look for the closest ledge
    int index_closest = -1;
    CollGroup *this_group = *stc_firstcollgroup;
    while (this_group != 0) // loop through ground links
    {

        // 2 passes, one for ground and one for dynamic lines
        int line_index, line_num;
        for (int i = 0; i < 2; i++)
        {
            // first pass, use floors
            if (i == 0)
            {
                line_index = this_group->desc->floor_start;          // first ground link
                line_num = line_index + this_group->desc->floor_num; // ground link num
            }
            // second pass, use dynamics
            else if (i == 1)
            {
                line_index = this_group->desc->dyn_start;          // first ground link
                line_num = line_index + this_group->desc->dyn_num; // ground link num
            }

            // loop through lines
            while (line_index < line_num)
            {
                // get all data for this line
                CollLine *this_line = &collline[line_index]; // ??? i actually dont know why i cant access this directly
                CollLineDesc *this_linedesc = this_line->desc;

                // check if this link is a ledge
                if (this_linedesc->is_ledge)
                {

                    // check both sides of this ledge
                    Vec3 ledge_pos;
                    for (int j = 0; j < 2; j++)
                    {
                        // first pass, check left
                        if (j == 0)
                        {
                            GrColl_GetGroundLineEndLeft(line_index, &ledge_pos);
                        }
                        else if (j == 1)
                        {
                            GrColl_GetGroundLineEndRight(line_index, &ledge_pos);
                        }

                        // is within the camera range
                        if ((ledge_pos.X > Stage_GetCameraLeft()) && (ledge_pos.X < Stage_GetCameraRight()) && (ledge_pos.Y > Stage_GetCameraBottom()) && (ledge_pos.Y < Stage_GetCameraTop()))
                        {

                            // check for any obstructions
                            float dir_mult;
                            if (j == 0) // left ledge
                                dir_mult = -1;
                            else if (j == 1) // right ledge
                                dir_mult = 1;
                            int ray_index;
                            int ray_kind;
                            Vec3 ray_angle;
                            Vec3 ray_pos;
                            float from_x = ledge_pos.X + (2 * dir_mult);
                            float to_x = from_x;
                            float from_y = ledge_pos.Y + 5;
                            float to_y = from_y - 10;
                            int is_ground = GrColl_RaycastGround(&ray_pos, &ray_index, &ray_kind, &ray_angle, -1, -1, -1, 0, from_x, from_y, to_x, to_y, 0);
                            if (is_ground == 0)
                            {
                                int is_closer = 0;

                                if (search_dir == -1) // check if to the left
                                {
                                    if ((ledge_pos.X > xpos_closest) && (ledge_pos.X < xpos_start))
                                        is_closer = 1;
                                }
                                else if (search_dir == 1) // check if to the right
                                {
                                    if ((ledge_pos.X < xpos_closest) && (ledge_pos.X > xpos_start))
                                        is_closer = 1;
                                }
                                else // check if any direction
                                {
                                    float dist_old = fabs(xpos_start - xpos_closest);
                                    float dist_new = fabs(xpos_start - ledge_pos.X);
                                    if (dist_new < dist_old)
                                        is_closer = 1;
                                }

                                // determine direction
                                if (is_closer)
                                {

                                    // now determine if this line is a ledge in this direction
                                    if (j == 0) // left ledge
                                    {
                                        CollLine *prev_line = &collline[this_linedesc->line_prev];          // ??? i actually dont know why i cant access this directly
                                        if ((this_linedesc->line_prev == -1) || (prev_line->is_rwall == 1)) // if prev line is a right wall / if prev line doesnt exist
                                        {

                                            // save info on this line
                                            xpos_closest = ledge_pos.X; // save left vert's X position
                                            index_closest = line_index;
                                            *ledge_dir = 1;
                                        }
                                    }
                                    else if (j == 1) // right ledge
                                    {
                                        CollLine *next_line = &collline[this_linedesc->line_next];          // ??? i actually dont know why i cant access this directly
                                        if ((this_linedesc->line_prev == -1) || (next_line->is_lwall == 1)) // if prev line is a right wall / if prev line doesnt exist
                                        {

                                            // save info on this line
                                            xpos_closest = ledge_pos.X; // save left vert's X position
                                            index_closest = line_index;
                                            *ledge_dir = -1;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                line_index++;
            }
        }

        // get next
        this_group = this_group->next;
    }

    return index_closest;
}
void Tdrop_PlaceOnTeeter(void)
{
    TdropData *event_data = event_vars->event_gobj->userdata;
    GOBJ *hmn = Fighter_GetGObj(0);
    FighterData *hmn_data = hmn->userdata;

    float ledge_dir;
    int line_index = Ledge_Find(event_data->side, 0.f, &ledge_dir);

    if (Stage_GetExternalID() != GRKINDEXT_IZUMI) {
        event_vars->Tip_Display(500 * 60, "Error:\nThis event only works on \nFountain of Dreams.");
        return;
    }

    Tdrop_InitVariables(event_data);
    // event_data->tip.refresh_displayed = 0;
    // event_data->tip.is_input_release = 0;
    // event_data->tip.refresh_num = 0;

    // get ledge position
    Vec3 ledge_pos;
    if (ledge_dir > 0)
        GrColl_GetGroundLineEndLeft(line_index, &ledge_pos);
    else
        GrColl_GetGroundLineEndRight(line_index, &ledge_pos);

    // remove velocity
    hmn_data->phys.self_vel.X = 0;
    hmn_data->phys.self_vel.Y = 0;

    // restore tether
    hmn_data->flags.used_tether = 0;

    // reset ecb lock
    //hmn_data->coll_data.flags &= ~0x10; // clear ecb lock bit "for fighters 0x10 is ecb lock enabled"
    //hmn_data->ecb_bot_lock_frames = 0;

    // Sleep first
    Fighter_EnterSleep(hmn, 0);
    Fighter_EnterRebirth(hmn);

    // face the towards ledge
    hmn_data->facing_direction = -ledge_dir;
    if (event_data->side < 0)
        hmn_data->coll_data.ground_index = TDROP_FOD_LEFT_LEDGE;
    else
        hmn_data->coll_data.ground_index = TDROP_FOD_RIGHT_LEDGE;

    // check starting position
    int start_pos = TdropOptions_Main[OPT_POS].val;

    // TODO: do this cleaner
SWITCH_START_POS:
    switch (start_pos)
    {
    case OPTPOS_RANDOM:
    {
        start_pos = HSD_Randi(OPTPOS_RANDOM);
        goto SWITCH_START_POS;
    }
    case OPTPOS_TEETER: 
    {
        // place player at teeter position
        hmn_data->phys.pos.X = ledge_pos.X;
        hmn_data->phys.pos.Y = ledge_pos.Y;
        hmn_data->phys.pos.Z = 0.f;

        Fighter_UpdatePosition(hmn);
        Fighter_SetGrounded(hmn_data);
        Fighter_EnterOttotto(hmn);
        Fighter_UpdatePosition(hmn);

        break;
    }
    // TODO: bug: player gets placed on the fod platforms when they're low enough
    case OPTPOS_STAGE:
    {
        // place player on stage next to ledge
        hmn_data->phys.pos.X = ledge_pos.X - -ledge_dir * 12.f;
        hmn_data->phys.pos.Y = ledge_pos.Y;
        hmn_data->phys.pos.Z = 0.f;

        Fighter_UpdatePosition(hmn);
        Fighter_SetGrounded(hmn_data);
        Fighter_EnterWait(hmn);
        Fighter_UpdatePosition(hmn);

        EnvironmentCollision_WaitLanding(hmn);
        Fighter_UpdatePosition(hmn);

        break;
    }
    case OPTPOS_DASH:
    {
        // place player in a suitable position away from the ledge so they can dash into a t drop
        hmn_data->phys.pos.X = ledge_pos.X - -ledge_dir * 40.f;
        hmn_data->phys.pos.Y = ledge_pos.Y;
        hmn_data->phys.pos.Z = 0.f;

        Fighter_UpdatePosition(hmn);
        Fighter_SetGrounded(hmn_data);
        Fighter_EnterWait(hmn);
        Fighter_UpdatePosition(hmn);

        EnvironmentCollision_WaitLanding(hmn);
        Fighter_UpdatePosition(hmn);

        break;
    }
    case OPTPOS_DASH_RANDOM: // TODO: per character distance
    {
        // place player in a random suitable position away from the ledge so they can dash into a t drop
        hmn_data->phys.pos.X = ledge_pos.X - -ledge_dir * (40.f + HSD_Randf() * 20.f);
        hmn_data->phys.pos.Y = ledge_pos.Y;
        hmn_data->phys.pos.Z = 0.f;

        Fighter_UpdatePosition(hmn);
        Fighter_SetGrounded(hmn_data);
        Fighter_EnterWait(hmn);
        Fighter_UpdatePosition(hmn);

        EnvironmentCollision_WaitLanding(hmn);
        Fighter_UpdatePosition(hmn);

        break;
    }
    }

    // avoid double reset in case user manually resets
    event_data->reset_timer = 0;

    // update camera box
    CmSubject *cam = event_data->cam;
    cam->cam_pos.X = ledge_pos.X + (ledge_dir * 20);
    cam->cam_pos.Y = ledge_pos.Y + 15;

    Fighter_UpdateCamera(hmn);
    
    // TODO: might be a similar bug after testing
    // Prevent double reset caused by normal getup -> ledge jump combo with an instant reset delay.
    //hmn_data->input.timer_lstick_tilt_y = 10;

    // -- this stuff is probably not needed?
    // // remove all particles
    // for (int i = 0; i < PTCL_LINKMAX; i++)
    // {
    //     Particle **ptcls = &stc_ptcl[i];
    //     Particle *ptcl = *ptcls;
    //     while (ptcl != 0)
    //     {

    //         Particle *ptcl_next = ptcl->next;

    //         // begin destroying this particle

    //         // subtract some value, 8039c9f0
    //         if (ptcl->gen != 0)
    //         {
    //             ptcl->gen->particle_num--;
    //         }
    //         // remove from generator? 8039ca14
    //         if (ptcl->gen != 0)
    //             psRemoveParticleAppSRT(ptcl);

    //         // delete parent jobj, 8039ca48
    //         psDeletePntJObjwithParticle(ptcl);

    //         // update most recent ptcl pointer
    //         *ptcls = ptcl->next;

    //         // free alloc, 8039ca54
    //         HSD_ObjFree((void *)0x804d0f60, ptcl);

    //         // decrement ptcl total
    //         u16 ptclnum = *stc_ptclnum;
    //         ptclnum--;
    //         *stc_ptclnum = ptclnum;

    //         // get next
    //         ptcl = ptcl_next;
    //     }
    // }

    // // remove all camera shake gobjs (p_link 18, entity_class 3)
    // GOBJ *gobj = (*stc_gobj_lookup)[MATCHPLINK_MATCHCAM];
    // while (gobj != 0)
    // {

    //     GOBJ *gobj_next = gobj->next;

    //     // if entity class 3 (quake)
    //     if (gobj->entity_class == 3)
    //     {
    //         GObj_Destroy(gobj);
    //     }

    //     gobj = gobj_next;
    // }
}
void Tdrop_InitVariables(TdropData *event_data)
{
    event_data->action_state.timer = 0;
    // event_data->action_state.is_ledgegrab = 0;
    // event_data->action_state.is_release = 0;
    // event_data->action_state.is_airdodge = 0;
    // event_data->action_state.is_finished = 0;

    // init action log
    for (u32 i = 0; i < countof(event_data->action_state.action_log); i++)
    {
        event_data->action_state.action_log[i] = 0;
    }
}

void Fighter_UpdatePosition(GOBJ *fighter)
{

    FighterData *fighter_data = fighter->userdata;

    // Update Position (Copy Physics XYZ into all ECB XYZ)
    fighter_data->coll_data.topN_Curr.X = fighter_data->phys.pos.X;
    fighter_data->coll_data.topN_Curr.Y = fighter_data->phys.pos.Y;
    fighter_data->coll_data.topN_Prev.X = fighter_data->phys.pos.X;
    fighter_data->coll_data.topN_Prev.Y = fighter_data->phys.pos.Y;
    fighter_data->coll_data.topN_CurrCorrect.X = fighter_data->phys.pos.X;
    fighter_data->coll_data.topN_CurrCorrect.Y = fighter_data->phys.pos.Y;
    fighter_data->coll_data.topN_Proj.X = fighter_data->phys.pos.X;
    fighter_data->coll_data.topN_Proj.Y = fighter_data->phys.pos.Y;

    // Update Collision Frame ID
    fighter_data->coll_data.coll_test = *stc_colltest;

    // Adjust JObj position (code copied from 8006c324)
    JOBJ *fighter_jobj = fighter->hsd_object;
    fighter_jobj->trans.X = fighter_data->phys.pos.X;
    fighter_jobj->trans.Y = fighter_data->phys.pos.Y;
    fighter_jobj->trans.Z = fighter_data->phys.pos.Z;
    JOBJ_SetMtxDirtySub(fighter_jobj);

    // Update Static Player Block Coords
    Fighter_SetPosition(fighter_data->ply, fighter_data->flags.ms, &fighter_data->phys.pos);
}
void Fighter_UpdateCamera(GOBJ *fighter)
{
    FighterData *fighter_data = fighter->userdata;

    // Update camerabox pos
    Fighter_UpdateCameraBox(fighter);

    // Update tween
    fighter_data->camera_subject->boundleft_curr = fighter_data->camera_subject->boundleft_proj;
    fighter_data->camera_subject->boundright_curr = fighter_data->camera_subject->boundright_proj;

    // update camera position
    Match_CorrectCamera();

    // reset onscreen bool
    //Fighter_UpdateOnscreenBool(fighter);
    fighter_data->flags.is_offscreen = 0;
}

// Initial Menu
EventMenu *Event_Menu = &TdropMenu_Main;