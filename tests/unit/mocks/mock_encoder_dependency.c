#include "mock_encoder_dependency.h"
#include <stddef.h>

void MockEncoderDependency_Prepare(EncoderTm4c123 *self, EncoderSide side) {
    *self = (EncoderTm4c123){0};
    self->config.side = side;
    self->config.mode = ENCODER_MODE_QUADRATURE;
    self->initialized = true;
}
EncoderTm4c123Status EncoderTm4c123_GetInfo(const EncoderTm4c123 *self,
                                           EncoderTm4c123Info *info) {
    if (self == NULL || info == NULL) { return ENCODER_TM4C123_ERROR_INVALID_ARGUMENT; }
    if (self->faulted) { return ENCODER_TM4C123_ERROR_FAULTED; }
    if (!self->initialized) { return ENCODER_TM4C123_ERROR_NOT_INITIALIZED; }
    *info = (EncoderTm4c123Info){.side=self->config.side,.mode=self->config.mode,.hint=self->hint};
    return ENCODER_TM4C123_OK;
}
EncoderTm4c123Status EncoderTm4c123_Sample(EncoderTm4c123 *self, uint64_t now_us,
                                          EncoderTm4c123Sample *sample) {
    EncoderTm4c123Info info;
    const EncoderTm4c123Status status = EncoderTm4c123_GetInfo(self, &info);
    if (status != ENCODER_TM4C123_OK) { return status; }
    if (sample == NULL) { return ENCODER_TM4C123_ERROR_INVALID_ARGUMENT; }
    *sample = (EncoderTm4c123Sample){.timestamp_us=now_us,.elapsed_us=1000U,
                                   .direction_source=ENCODER_DIRECTION_MEASURED};
    return ENCODER_TM4C123_OK;
}
EncoderTm4c123Status EncoderTm4c123_SetDirectionHint(EncoderTm4c123 *self, EncoderDirectionHint hint) {
    (void)self;
    (void)hint;
    return ENCODER_TM4C123_ERROR_UNSUPPORTED;
}
