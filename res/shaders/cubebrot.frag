// Cubebrot

#define d 3.0
#define B 256.0

vec2 func(in vec2 z, in vec2 c) {
    float temp_x = z.x;
    z.x = pow(temp_x, 3) - 3 * temp_x * z.y * z.y + c.x;
    z.y = 3 * temp_x * temp_x * z.y - pow(z.y, 3) + c.y;
    return z;
}
