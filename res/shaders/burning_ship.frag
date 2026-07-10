// Burning ship
#define d 2.0
#define B 64.0
vec2 func(in vec2 z, in vec2 c) {
    float temp_x = z.x * z.x - z.y * z.y + c.x;
    z.y = 2 * abs(z.x * z.y) - c.y;
    z.x = temp_x;
    return z;
}