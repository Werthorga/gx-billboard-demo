// adapted from	the	original triangle demo from

// whoever wrote the triangle demo

// enjoy

#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <math.h>
#include <gccore.h>
#include <wiiuse/wpad.h>
#include <fat.h>

#include "meshes.h"

GXRModeObj	*screenMode;
static void	*frameBuffer;
static vu8	readyForCopy;
#define	FIFO_SIZE (256*1024)

float z = 0.0f;
float r = 10.0f;

void draw_billboard (Mtx view);
void draw_cube (Mtx view);

void update_screen(Mtx viewMatrix);
static void	copy_buffers(u32 unused);

float3_t* billboard_model;
float3_t* cube_model;
float3_t* cube_normal;
float3_t* arr; // main array for all vtx data...

GXLightObj light;
GXLightObj light_spec;

guVector camera;
guVector up =	{0.0F, 1.0F, 0.0F};
guVector look	= {0.0F, 0.0F, -1.0f};

int	main(void) {
	Mtx	view;
	Mtx44	projection;
	GXColor	backgroundColor	= {0, 0, 0,	255};
	void *fifoBuffer = NULL;

	VIDEO_Init();
	WPAD_Init();
	PAD_Init();

	screenMode = VIDEO_GetPreferredMode(NULL);

	frameBuffer	= SYS_AllocateFramebuffer(screenMode);

	VIDEO_Configure(screenMode);
	VIDEO_SetNextFramebuffer(frameBuffer);
	VIDEO_SetPostRetraceCallback(copy_buffers);
	VIDEO_SetBlack(false);
	VIDEO_Flush();

	fifoBuffer = MEM_K0_TO_K1(memalign(32,FIFO_SIZE));
	memset(fifoBuffer,	0, FIFO_SIZE);

	GX_Init(fifoBuffer, FIFO_SIZE);
	GX_SetCopyClear(backgroundColor, 0x00ffffff);
	GX_SetViewport(0,0,screenMode->fbWidth,screenMode->efbHeight,0,1);
	GX_SetDispCopyYScale((f32)screenMode->xfbHeight/(f32)screenMode->efbHeight);
	GX_SetScissor(0,0,screenMode->fbWidth,screenMode->efbHeight);
	GX_SetDispCopySrc(0,0,screenMode->fbWidth,screenMode->efbHeight);
	GX_SetDispCopyDst(screenMode->fbWidth,screenMode->xfbHeight);
	GX_SetCopyFilter(screenMode->aa,screenMode->sample_pattern,
					 GX_TRUE,screenMode->vfilter);
	GX_SetFieldMode(screenMode->field_rendering,
					((screenMode->viHeight==2*screenMode->xfbHeight)?GX_ENABLE:GX_DISABLE));

	
	GX_CopyDisp(frameBuffer,GX_TRUE);
	GX_SetDispCopyGamma(GX_GM_1_0);

	//guPerspective(projection, 45, (f32)(screenMode->viWidth/screenMode->viHeight), 0.01F,	1000.0F);
	guPerspective(projection, 45, 1.33f, 0.01F,	1000.0F); // this makes squares look squarey and not rectangly
	GX_LoadProjectionMtx(projection, GX_PERSPECTIVE);

	// introducing my very fucky way to allocate vertex data in heap

	int bbarr_size = billboard_vert_count*sizeof(float3_t);
	int cvarr_size = cube_vert_count*sizeof(float3_t);
	int cnarr_size = cvarr_size; // one normal for each vertex

	arr = (float3_t*)memalign(32, 256*sizeof(float3_t));
	billboard_model = arr; // start of array

	// offsets from start of array
	cube_model = arr + bbarr_size;
	cube_normal = arr + bbarr_size + cvarr_size;

	memcpy(billboard_model, billboard_verts, bbarr_size);
	memcpy(cube_model, cube, cvarr_size);
	memcpy(cube_normal, cube_nrm, cnarr_size);

	// lighting

	GXColor lcol = {255, 255, 255, 255};
	GX_InitLightPos(&light, 0.0f, 0.0f, 0.0f);
	GX_InitLightColor(&light, lcol);
	GX_SetChanAmbColor(GX_COLOR0A0, {32,32,32,255});
	GX_SetChanAmbColor(GX_COLOR1A1, {0, 0, 255, 255});
	//GX_SetChanMatColor(GX_COLOR0A0, {0, 0, 0, 255});
	GX_SetChanMatColor(GX_COLOR1A1, {56, 56, 56, 255});

	GX_InitSpecularDir(&light_spec, 0.0f, 0.0f, 0.0f);
	GX_InitLightShininess(&light_spec, 12);
	GX_InitLightColor(&light_spec, lcol);
	
	GX_SetNumTexGens(0);
	
	GX_SetNumTevStages(2);
	GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0);
	GX_SetTevOrder(GX_TEVSTAGE1, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR1A1);
	GX_SetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
	GX_SetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_ENABLE, GX_TEVPREV);
	GX_SetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_RASC, GX_CC_ONE, GX_CC_CPREV);

	while (1)
	{
		// le wacky camera movement
		camera = {r*cos(0.025f*z), 5*sin(0.025f*z), r*sin(0.025f*z)};
		guLookAt(view, &camera,	&up, &look);

		guMtxTransApply(view,view, 0.0f, 0.0f, 0.0f);
		
		GX_SetViewport(0,0,screenMode->fbWidth,screenMode->efbHeight,0,1);
		//GX_InvVtxCache();
		//GX_InvalidateTexAll();
		update_screen(view);

		WPAD_ScanPads();
		PAD_ScanPads();
		if (WPAD_ButtonsDown(0) & WPAD_BUTTON_HOME) break;
		if (PAD_ButtonsDown(0) & PAD_BUTTON_START) break;
	}
	free(arr);
	
	exit(0);
}

guVector ax = {0,1,0};


void draw_billboard (Mtx view)
{
	Mtx m, mv;
	float3_t vtx;
	GX_InvVtxCache();
	GX_InvalidateTexAll();

	GX_SetCullMode(GX_CULL_NONE);
	GX_ClearVtxDesc();
	GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
	GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);
	//GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);

	GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS,	GX_POS_XYZ,	GX_F32, 0);
	GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGB, GX_RGB8,	0);

	// disable lighting
	GX_SetNumChans(2);
	GX_SetChanCtrl(GX_COLOR0A0,GX_DISABLE,GX_SRC_REG,GX_SRC_REG,GX_LIGHT0,GX_DF_CLAMP,GX_AF_NONE);
	GX_SetChanCtrl(GX_COLOR1A1,GX_DISABLE,GX_SRC_REG,GX_SRC_VTX,GX_LIGHT1,GX_DF_NONE,GX_AF_SPEC);
	
	guMtxIdentity(m);

	guMtxConcat(view, m, mv);

	guMtxTransApply(mv, mv, 0.0F,	0.0F, -50.0F);
	guMtxConcat(view, m, mv);

	// simple way to make a billboard
	// is to make the upper 3x3 identity

	guMtxRowCol(mv, 0, 0) = 1;
	guMtxRowCol(mv, 0, 1) = 0;
	guMtxRowCol(mv, 0, 2) = 0;

	guMtxRowCol(mv, 1, 0) = 0;
	guMtxRowCol(mv, 1, 1) = 1;
	guMtxRowCol(mv, 1, 2) = 0;

	guMtxRowCol(mv, 2, 0) = 0;
	guMtxRowCol(mv, 2, 1) = 0;
	guMtxRowCol(mv, 2, 2) = 1;

	GX_LoadPosMtxImm(mv, GX_PNMTX0);
	
	GX_Begin(GX_TRIANGLES, GX_VTXFMT0, 6);

		for (uint8_t v = 0; v < billboard_vert_count; v += 3)
		{
			vtx = billboard_model[billboard_idx[v]];
			GX_Position3f32(
				vtx.x,
				vtx.y,
				vtx.z);
			GX_Color3u8(0xFF, 0xFF, 0xFF);

			vtx = billboard_model[billboard_idx[v+1]];
			GX_Position3f32(
				vtx.x,
				vtx.y,
				vtx.z);
			GX_Color3u8(0xFF, 0xFF, 0xFF);

			vtx = billboard_model[billboard_idx[v+2]];
			GX_Position3f32(
				vtx.x,
				vtx.y,
				vtx.z);
			GX_Color3u8(0xFF, 0xFF, 0xFF);
		}

	GX_End();
}

void draw_cube (Mtx view)
{
	Mtx m, mv;
	float3_t vtx, nrm;
	GX_InvVtxCache();
	GX_InvalidateTexAll();

	GX_SetCullMode(GX_CULL_FRONT);
	GX_ClearVtxDesc();
	GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
	GX_SetVtxDesc(GX_VA_NRM, GX_DIRECT);
	GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);

	GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS,	GX_POS_XYZ,	GX_F32, 0);
	GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM,	GX_NRM_XYZ,	GX_F32, 0);
	GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGB, GX_RGB8,	0);

	// enable lighting
	// use vertex colors as material color, duUuUh
	GX_SetNumChans(2);
	GX_SetChanCtrl(GX_COLOR0A0,GX_ENABLE,GX_SRC_REG,GX_SRC_VTX,GX_LIGHT0,GX_DF_CLAMP,GX_AF_NONE);
	GX_SetChanCtrl(GX_COLOR1A1,GX_ENABLE,GX_SRC_REG,GX_SRC_REG,GX_LIGHT1,GX_DF_NONE,GX_AF_SPEC);
	GX_LoadLightObj(&light, GX_LIGHT0);
	GX_LoadLightObj(&light_spec, GX_LIGHT1);
	
	guMtxIdentity(m);
	guMtxTransApply(m,m,0,0,-5.0f);
	guMtxConcat(view, m, mv);
	guMtxTransApply(mv, mv, 0.0F,	0.0F, -50.0F);
	guMtxConcat(view, m, mv);

	GX_LoadPosMtxImm(mv, GX_PNMTX0);
	
	GX_Begin(GX_TRIANGLES, GX_VTXFMT0, cube_vert_count);
	
		for (uint8_t v = 0; v < cube_vert_count; v += 3)
		{
			vtx = cube_model[cube_idx[v]];
			nrm = cube_normal[cube_idx[v]];
			GX_Position3f32(
				vtx.x,
				vtx.y,
				vtx.z);
			GX_Normal3f32(
				nrm.x,
				nrm.y,
				nrm.z);
			GX_Color3u8(0xCD, 0x77, 0xFF);

			vtx = cube_model[cube_idx[v+1]];
			nrm = cube_normal[cube_idx[v+1]];
			GX_Position3f32(
				vtx.x,
				vtx.y,
				vtx.z);
			GX_Normal3f32(
				nrm.x,
				nrm.y,
				nrm.z);
			GX_Color3u8(0xCD, 0x77, 0xFF);

			vtx = cube_model[cube_idx[v+2]];
			nrm = cube_normal[cube_idx[v+2]];
			GX_Position3f32(
				vtx.x,
				vtx.y,
				vtx.z);
			GX_Normal3f32(
				nrm.x,
				nrm.y,
				nrm.z);
			GX_Color3u8(0xCD, 0x77, 0xFF);
		}

	GX_End();
}

void update_screen(	Mtx	viewMatrix )
{
	draw_billboard(viewMatrix);
	draw_cube(viewMatrix);

	GX_DrawDone();
	readyForCopy = GX_TRUE;

	VIDEO_WaitVSync();
	//r += 0.01f;
	z += 0.80f;
	return;
}

static void	copy_buffers(u32 count __attribute__ ((unused)))
{
	if (readyForCopy==GX_TRUE) {
		GX_SetZMode(GX_TRUE, GX_LEQUAL,	GX_TRUE);
		GX_SetColorUpdate(GX_TRUE);
		GX_SetAlphaUpdate(GX_TRUE);
		GX_CopyDisp(frameBuffer,GX_TRUE);
		GX_Flush();
		readyForCopy = GX_FALSE;
	}
}
