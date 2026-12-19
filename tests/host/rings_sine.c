/* MOD: host test of Rings: the firmware's sine table (wavetable.c: a cosine
 * from -1, 4096 + 1 entries), filled at start instead of the generated one */
#include <stdint.h>
#include <math.h>
int16_t sine_table[4097];
void rings_sineInit(void)
{
	for(int i = 0; i <= 4096; i++)
		sine_table[i] = (int16_t)lrint(-32767.0 * cos(2.0 * M_PI * i / 4096.0));
}
