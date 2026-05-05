#include "QUAV.h"

#include <qmath.h>
#include <float.h>

#include <QtGlobal>

namespace QUAV
{
    float limitAngleToPMPIf(double angle)
    {
        if (angle > -20.0*M_PI && angle < 20*M_PI)
        {
            while (angle >   ((float)M_PI+FLT_EPSILON)) {angle -= 2.0f * (float)M_PI;}
            while (angle <=- ((float)M_PI+FLT_EPSILON)) {angle += 2.0f * (float)M_PI;}
        }
        else
        {
            // Approximate
            angle = fmodf(angle, (float)M_PI);
        }
        return angle;
    }
}
