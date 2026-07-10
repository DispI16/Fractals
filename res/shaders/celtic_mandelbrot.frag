// Celtic mandelbrot

#define d 2.0
#define B 256.0

vec2 func(in vec2 z, in vec2 c) {
    float temp_x = z.x;
    z.x = abs(temp_x * temp_x - z.y * z.y) + c.x;
    z.y = -2 * temp_x * z.y - c.y;
    return z;
}
