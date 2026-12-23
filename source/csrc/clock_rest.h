/* What turns on the Clockwork Armor (made with its meshes, clock.py): each mesh, the joint of his it is on, and its wheels:
 * where each turns, about what, how fast, and how (clock.c). In the frame of that joint. */
enum { WHEELS = 6 };
typedef struct { float at[3], way[3], speed; int32_t kind; } wheel;
static const struct { const char* path; int32_t joint, count; wheel wheels[WHEELS]; } WORKS[CLOCK_WORKS] = {
    {"assets/original/clock-works-chest.glb", 5, 4, {{{0.2382f, 0.0200f, 0.0635f}, {1.0000f, 0.0000f, 0.0000f}, 1.0000f, 0},
        {{0.2382f, -0.0329f, 0.0483f}, {1.0000f, 0.0000f, 0.0000f}, -1.4444f, 0},
        {{0.2382f, -0.0141f, 0.0020f}, {1.0000f, 0.0000f, 0.0000f}, 1.1818f, 0},
        {{-0.0901f, 0.0000f, 0.0175f}, {-1.0000f, 0.0000f, 0.0000f}, 1.0000f, 1}}},
    {"assets/original/clock-works-belt.glb", 2, 1, {{{0.1107f, 0.0000f, 0.0789f}, {1.0000f, 0.0000f, 0.0000f}, 1.0000f, 2}}},
    {"assets/original/clock-works-shoulder-l.glb", 73, 2, {{{-0.0023f, 0.0785f, 0.0175f}, {0.0000f, 0.9578f, 0.2873f}, 1.0000f, 0},
        {{-0.0911f, 0.0984f, -0.0490f}, {0.0000f, 0.9578f, 0.2873f}, -1.8750f, 0}}},
    {"assets/original/clock-works-gauntlet-l.glb", 75, 2, {{{0.0028f, 0.0420f, 0.0890f}, {0.0000f, -0.0995f, 0.9950f}, 1.0000f, 0},
        {{0.0647f, 0.0621f, 0.0910f}, {0.0000f, -0.0995f, 0.9950f}, -1.6250f, 0}}},
    {"assets/original/clock-works-shin-l.glb", 99, 1, {{{0.0334f, 0.0012f, -0.0006f}, {0.9950f, 0.0000f, 0.0995f}, 0.8000f, 0}}},
    {"assets/original/clock-works-shoulder-r.glb", 53, 2, {{{-0.0023f, -0.0772f, 0.0175f}, {0.0000f, -0.9578f, 0.2873f}, 1.0000f, 0},
        {{-0.0911f, -0.0972f, -0.0490f}, {0.0000f, -0.9578f, 0.2873f}, -1.8750f, 0}}},
    {"assets/original/clock-works-gauntlet-r.glb", 55, 2, {{{0.0028f, -0.0408f, 0.0890f}, {0.0000f, 0.0995f, 0.9950f}, 1.0000f, 0},
        {{0.0647f, -0.0608f, 0.0910f}, {0.0000f, 0.0995f, 0.9950f}, -1.6250f, 0}}},
    {"assets/original/clock-works-shin-r.glb", 93, 1, {{{0.0334f, 0.0000f, -0.0006f}, {0.9950f, 0.0000f, 0.0995f}, -0.8000f, 0}}},
    {"assets/original/clock-works-orrery.glb", 8, 6, {{{0.0600f, 0.0009f, 0.1200f}, {0.0000f, 0.0000f, 1.0000f}, 0.5500f, 3},
        {{0.0600f, 0.0009f, 0.1200f}, {0.0000f, 0.0000f, 1.0000f}, -0.8000f, 3},
        {{0.0600f, 0.0009f, 0.1200f}, {0.0000f, 0.0000f, 1.0000f}, -0.3200f, 3},
        {{0.0600f, 0.0009f, 0.1200f}, {0.0000f, 0.0000f, 1.0000f}, 0.4200f, 3},
        {{0.0600f, 0.0009f, 0.1200f}, {0.0000f, 0.0000f, 1.0000f}, 1.5000f, 3},
        {{0.0600f, 0.0009f, 0.1200f}, {0.0000f, 0.0000f, 1.0000f}, 2.1000f, 3}}}};
/* The mouths of his two whistles, from joint 5. */
static const float WHISTLES[2][3] = {{-0.1441f, 0.1320f, 0.1555f}, {-0.1441f, -0.1320f, 0.1555f}};
