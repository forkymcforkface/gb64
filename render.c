#include "render.h"
#include "static.h"
#include "src/debug_out.h"
#include "memory.h"
#include "src/assert.h"
#include "tex/textures.h"
#include "src/sprite.h"
#include "src/spritefont.h"
#include "src/gameboy.h"

/*
 * Task header.
 */
OSTask          taskHeader =
{
	M_GFXTASK,		/* type of task */
	OS_TASK_DP_WAIT,	/* flags - wait for DP to be available */
	NULL,			/* ucode boot (fill in later) */
	0,			/* ucode boot size (fill in later) */
	NULL,			/* ucode (fill in later) */
	SP_UCODE_SIZE,		/* ucode size */
	NULL,			/* ucode data (fill in later) (to init DMEM) */
	SP_UCODE_DATA_SIZE,	/* ucode data size */
	&dram_stack[0],		/* stack used by ucode */
	SP_DRAM_STACK_SIZE8,	/* size of stack */
	&rdp_output[0],		/* fifo output buffer start */
	&rdp_output[0]+RDP_OUTPUT_LEN,	/* fifo output buffer end */
	NULL,			/* display list pointer (fill in later) */
	0,			/* display list size (ignored) */
	NULL,			/* yield buffer (used if yield will occur) */
	0			/* yield buffer length */
};

/*
 * global variables
 */
Dynamic		dynamic;	/* dynamic data */
int		draw_buffer=0;	/* frame buffer being updated (0 or 1) */
int		fontcol[4];	/* color for shadowed fonts */
u16* cfb;
u8 isBlack = 1;
static int gScreenWidth = MAX_SCREEN_WD;
static int gScreenHeight = MAX_SCREEN_HT;
static int gActiveScale = ScreenScale2;
static void setVideoFeatures()
{
    osViSetSpecialFeatures(OS_VI_GAMMA_OFF |
        OS_VI_GAMMA_DITHER_OFF |
        OS_VI_DIVOT_OFF |
        OS_VI_DITHER_FILTER_OFF);
}

static int getViMode(int progressive)
{
    switch (osTvType)
    {
        case 0:
            return progressive ? OS_VI_PAL_LPN1 : OS_VI_PAL_HPF1;
        case 2:
            return progressive ? OS_VI_MPAL_LPN1 : OS_VI_MPAL_HPF1;
        default:
            return progressive ? OS_VI_NTSC_LPN1 : OS_VI_NTSC_HPF1;
    }
}

static void setVideoMode(int scale)
{
    int progressive = scale == ScreenScale1;

    gActiveScale = scale;
    gScreenWidth = progressive ? 320 : MAX_SCREEN_WD;
    gScreenHeight = progressive ? 240 : MAX_SCREEN_HT;
    osViSetMode(&osViModeTable[getViMode(progressive)]);
    setVideoFeatures();
}

int getScreenWidth()
{
    return gScreenWidth;
}

int getScreenHeight()
{
    return gScreenHeight;
}

void initVideo()
{
    setVideoMode(gActiveScale);
}

void clearColorBuffers()
{
    zeroMemory(cfb, sizeof(u16) * BUFFER_COUNT * MAX_SCREEN_WD * MAX_SCREEN_HT);
}

void setVideoScale(int scale)
{
    if (scale == gActiveScale)
        return;
    osViBlack(1);
    setVideoMode(scale);
    draw_buffer = 0;
    clearColorBuffers();
    osViSwapBuffer(getColorBuffer());
    draw_buffer = 1;
    isBlack = 1;
}

void renderDebugLog()
{
	int x, y;
	x = 18;
    y = 18;

    spriteSetColor(gGBFont.spriteLayer, 55, 255, 155, 255);

    char *cstring = getDebugString();

    renderText(&gGBFont, cstring, 18, 18, 0);
}

void renderFrame(int clear)
{
    OSTask* theadp = &taskHeader;
    Dynamic* dynamicp = &dynamic;
    Gfx* glistp = dynamicp->glist;

    /*
    * Tell RCP where each segment is
    */
    gSPSegment(glistp++, 0, 0x0);	/* physical segment */

    gDPSetColorImage(glistp++, G_IM_FMT_RGBA, G_IM_SIZ_16b, getScreenWidth(), OS_K0_TO_PHYSICAL(getColorBuffer()));

    if (clear)
    {
        gDPSetFillColor(glistp++, GPACK_RGBA5551(1, 1, 1, 1) << 16 | GPACK_RGBA5551(1, 1, 1, 1));
        gDPSetCycleType(glistp++, G_CYC_FILL);
        gDPFillRectangle(glistp++, 0, 0, getScreenWidth()-1, getScreenHeight()-1);
    }
    /*
    * Initialize RCP state.
    */
    gSPDisplayList(glistp++, init_dl);
    gDPSetScissor(glistp++, G_SC_NON_INTERLACE, 0, 0, getScreenWidth(), getScreenHeight());

    gDPPipeSync(glistp++);
    gDPSetCycleType(glistp++, G_CYC_1CYCLE);

    renderDebugLog();

    finishSprites(&glistp);

    gDPFullSync(glistp++);
    gSPEndDisplayList(glistp++);

    teqassert(glistp <= dynamicp->glist + GLIST_LEN);

    theadp->t.ucode_boot = (u64 *) rspbootTextStart;
    theadp->t.ucode_boot_size = 
            (u32) rspbootTextEnd - (u32) rspbootTextStart;

    theadp->t.ucode = (u64 *) gspF3DEX2_fifoTextStart;
    theadp->t.ucode_data = (u64 *) gspF3DEX2_fifoDataStart;

    theadp->t.data_ptr = (u64 *) dynamicp->glist;
    theadp->t.data_size = 
        (u32) ((glistp - dynamicp->glist) * sizeof(Gfx));

    osWritebackDCache(&dynamic, sizeof(dynamic));
    osSpTaskStart(theadp);
    (void)osRecvMesg(&rdpMessageQ, NULL, OS_MESG_BLOCK);

    if (isBlack)
    {
        isBlack = 0;
	    osViBlack(0);
    }

    osViSwapBuffer(getColorBuffer());
    while (!MQ_IS_EMPTY(&retraceMessageQ))
    {
        (void) osRecvMesg(&retraceMessageQ, NULL, OS_MESG_NOBLOCK);
    }
    (void) osRecvMesg(&retraceMessageQ, NULL, OS_MESG_BLOCK);

    draw_buffer = (draw_buffer + 1) % BUFFER_COUNT;
}

u16* getColorBuffer()
{
    return cfb + draw_buffer * (getScreenWidth() * getScreenHeight());
}

void* initColorBuffers(void* memoryEnd)
{
    cfb = (u16*)memoryEnd - BUFFER_COUNT * MAX_SCREEN_WD * MAX_SCREEN_HT;
    clearColorBuffers();
    return cfb;
}
