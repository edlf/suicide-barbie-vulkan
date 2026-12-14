#include "BaseEffect.h"
#include <stdlib.h>
#include <algorithm>

using namespace mutalisk;
using namespace mutalisk::effects;

void BaseEffect::clearInput(Input &i)
{
    i.lights.count = 0;
    i.surface = 0;
    i.matrices = 0;
}
