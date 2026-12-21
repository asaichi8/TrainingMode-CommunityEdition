#include "../MexTK/mex.h"
#include "events.h"

#define TDROP_FOD_LEFT_LEDGE 0x03
#define TDROP_FOD_RIGHT_LEDGE 0x07

typedef struct TdropData TdropData;

struct TdropData
{
    EventDesc *event_desc;
    int side;
    bool was_successful;
    s16 reset_timer;
    //GOBJ *hitlog_gobj;
    CmSubject *cam;
    struct
    {
        //float airdodge_angle;
        int total_count;
        int successful_count;
    } hud;
    struct
    {
        int timer;
        // u8 is_ledgegrab : 1;
        // u8 is_release : 1;
        // u8 is_airdodge : 1;
        // u8 is_finished : 1;
        u8 action_log[30];
    } action_state;
    struct
    {
        // s16 refresh_num;     // number of times refreshed
        // u8 refresh_cond_num; // number of times tip condition has been met
        // u8 refresh_displayed : 1;
        // u8 is_input_release : 1;
    } tip;
};

void Event_Init(GOBJ *gobj);
void Event_Think(GOBJ *event);
void Event_Exit(GOBJ *menu);
void Event_Update(void);

void Tdrop_FtInit(TdropData *event_data);
void Tdrop_PlaceOnTeeter(void);
void Tdrop_InitVariables(TdropData *event_data);
void Tdrop_ResetThink(TdropData *event_data, GOBJ *hmn);

int Ledge_Find(int search_dir, float xpos_start, float *ledge_dir);
void Fighter_UpdateCamera(GOBJ *fighter);
void Fighter_UpdatePosition(GOBJ *fighter);
void Fighter_EnterOttotto(GOBJ *fighter);