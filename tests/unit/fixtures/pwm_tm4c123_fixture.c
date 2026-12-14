#include "pwm_tm4c123_fixture.h"
PwmTm4c123 pwm, other;
PwmTm4c123Config cfg;
void PwmFixture_Setup(void) { pwm=(PwmTm4c123){0}; other=(PwmTm4c123){0}; cfg=(PwmTm4c123Config){.period_ticks=25000U}; MockTivaware_Reset(); }
void PwmFixture_Teardown(void) { mock.gpio_ready=true; mock.pwm_ready=true; if(pwm.initialized){STATUS(OK,PwmTm4c123_Deinit(&pwm));} if(other.initialized){STATUS(OK,PwmTm4c123_Deinit(&other));} }
void PwmFixture_Init(uint32_t period) { cfg.period_ticks=period; STATUS(OK,PwmTm4c123_Init(&pwm,&cfg)); }
