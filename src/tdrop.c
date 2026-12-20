#include "tdrop.h"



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
    Ledgedash_FtInit(event_data);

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

    // Ledgedash_ResetThink(event_data, hmn);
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

void Tdrop_PlaceOnTeeter(void)
{
    TdropData *event_data = event_vars->event_gobj->userdata;
    GOBJ *hmn = Fighter_GetGObj(0);
    FighterData *hmn_data = hmn->userdata;

    // ...
}