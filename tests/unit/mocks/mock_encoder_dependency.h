#ifndef LITTLEBOT_MOCK_ENCODER_DEPENDENCY_H
#define LITTLEBOT_MOCK_ENCODER_DEPENDENCY_H
#include "littlebot_hal/hardware_driver/encoder_tm4c123_tivaware.h"
/** Synthetic quadrature dependency used only by isolated Motor/Motor-PWM tests. */
void MockEncoderDependency_Prepare(EncoderTm4c123 *self, EncoderSide side);
#endif
