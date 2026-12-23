/* The Orrery's ears (made with their meshes, clock.py), his left and his right, in the frame of the joint each hangs on: the
 * wheels, where the wing's fingers meet, what they fan out about and what the wing leans back about, his ear's last joint;
 * and how far each finger turns to be folded away. */
enum { EAR_WHEELS = 3, FINGERS = 6 };
static const struct { struct { float at[3], way[3], speed; } wheel[EAR_WHEELS]; float root[3], fan[3], back[3], tip[3]; } EAR[2] = {
    {{{{-0.0680f, 0.1308f, 0.0795f}, {0.8977f, 0.3838f, 0.2163f}, 1.0000000f},
      {{-0.1061f, 0.1701f, 0.1680f}, {0.8977f, 0.3838f, 0.2163f}, -1.5555556f},
      {{-0.1388f, 0.2381f, 0.1830f}, {0.8977f, 0.3838f, 0.2163f}, 1.7500000f}},
     {-0.0434f, 0.0277f, 0.0218f}, {0.8977f, 0.3838f, 0.2163f}, {0.0515f, -0.5790f, 0.8137f}, {-0.1727f, 0.2447f, 0.1654f}},
    {{{{-0.0680f, -0.1289f, 0.0795f}, {0.8977f, -0.3838f, 0.2163f}, 1.0000000f},
      {{-0.1061f, -0.1683f, 0.1680f}, {0.8977f, -0.3838f, 0.2163f}, -1.5555556f},
      {{-0.1388f, -0.2363f, 0.1830f}, {0.8977f, -0.3838f, 0.2163f}, 1.7500000f}},
     {-0.0434f, -0.0259f, 0.0218f}, {-0.8977f, 0.3838f, -0.2163f}, {-0.0515f, -0.5790f, -0.8137f}, {-0.1727f, -0.2447f, 0.1654f}}};
static const float FOLD[FINGERS] = {-0.8203f, -0.5498f, -0.2967f, -0.0960f, 0.1571f, 0.4451f};
