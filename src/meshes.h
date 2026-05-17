// TYPES

typedef struct __attribute__((packed))
{
    float x, y, z;
} float3_t;

typedef struct __attribute__((packed))
{
    float x, y;
} float2_t;

// BILLBOARD

static float3_t billboard_verts[] =
{
    {1.0f, 1.0f, 0.0f},
    {-1.0f, 1.0f, 0.0f},
    {1.0f, -1.0f, 0.0f},
    {-1.0f, -1.0f, 0.0f}
};

static uint16_t billboard_idx[] =
{
    0, 1, 2, 1, 3, 2
};

int billboard_face_count = 2;
int billboard_vert_count = 6;

// CUBE

static float3_t cube[] =
{
    {-1.0f, -1.0f, -1.0f},
    {-1.0f, -1.0f, 1.0f},
    {-1.0f, 1.0f, -1.0f},
    {-1.0f, 1.0f, 1.0f},
    {1.0f, -1.0f, -1.0f},
    {1.0f, -1.0f, 1.0f},
    {1.0f, 1.0f, -1.0f},
    {1.0f, 1.0f, 1.0f}
};

static float3_t cube_nrm[] =
{
    {-1.0f, -1.0f, -1.0f},
    {-1.0f, -1.0f, 1.0f},
    {-1.0f, 1.0f, -1.0f},

    {-1.0f, 1.0f, 1.0f},
    {1.0f, -1.0f, -1.0f},
    {1.0f, -1.0f, 1.0f},

    {1.0f, 1.0f, -1.0f},
    {1.0f, 1.0f, 1.0f},
};

static uint16_t cube_idx[] =
{
    0,3,2,
    2,7,6,
    6,5,4,
    4,1,0,
    2,4,0,
    7,1,5,
    0,1,3,
    2,3,7,
    6,7,5,
    4,5,1,
    2,6,4,
    7,3,1
};

int cube_face_count = 6*2;
int cube_vert_count = 36;

// FLOOR