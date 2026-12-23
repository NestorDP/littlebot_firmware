#include "unity.h"
#include "mock_tivaware.h"
#include "mock_hwreg.h"
#include "driverlib/qei.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/sysctl.h"
#include "inc/hw_memmap.h"
#include "inc/hw_gpio.h"
#include "inc/hw_qei.h"
#include "inc/hw_types.h"

void setUp(void) { MockTivaware_Reset(); }
void tearDown(void) {}

static void TestReadyAndResetIsolation(void) {
    mock.qei1.ready_after=2U;
    SysCtlPeripheralEnable(SYSCTL_PERIPH_QEI1);
    TEST_ASSERT_FALSE(SysCtlPeripheralReady(SYSCTL_PERIPH_QEI1));
    TEST_ASSERT_FALSE(SysCtlPeripheralReady(SYSCTL_PERIPH_QEI1));
    TEST_ASSERT_TRUE(SysCtlPeripheralReady(SYSCTL_PERIPH_QEI1));
    TEST_ASSERT_EQUAL_UINT32(3U,mock.qei1.polls);
    TEST_ASSERT_EQUAL_UINT32(1U,mock.qei1.enables);
    TEST_ASSERT_EQUAL_UINT32(0U,mock.qei0.polls);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_QEI0);
    TEST_ASSERT_TRUE(SysCtlPeripheralReady(SYSCTL_PERIPH_QEI0));
    QEIConfigure(QEI0_BASE,QEI_CONFIG_CAPTURE_A_B,UINT32_MAX);
    QEIConfigure(QEI1_BASE,QEI_CONFIG_CLOCK_DIR,UINT32_MAX);
    QEIEnable(QEI0_BASE); QEIEnable(QEI1_BASE);
    QEIPositionSet(QEI0_BASE,123U); QEIPositionSet(QEI1_BASE,UINT32_MAX);
    MockQei_Advance(QEI1_BASE,1);
    TEST_ASSERT_EQUAL_UINT32(0U,QEIPositionGet(QEI1_BASE));
    MockQei_Advance(QEI1_BASE,-1);
    TEST_ASSERT_EQUAL_UINT32(UINT32_MAX,QEIPositionGet(QEI1_BASE));
    QEIDisable(QEI1_BASE);
    TEST_ASSERT_BITS_HIGH(QEI_CTL_ENABLE,MockHwreg_Read(QEI1_BASE+QEI_O_CTL));
    SysCtlPeripheralReset(SYSCTL_PERIPH_QEI1);
    TEST_ASSERT_BITS_LOW(QEI_CTL_ENABLE,MockHwreg_Read(QEI1_BASE+QEI_O_CTL));
    TEST_ASSERT_BITS_HIGH(QEI_CTL_ENABLE,MockHwreg_Read(QEI0_BASE+QEI_O_CTL));
    TEST_ASSERT_EQUAL_UINT32(123U,QEIPositionGet(QEI0_BASE));
    TEST_ASSERT_EQUAL_UINT32(0U,mock.qei0.resets);
    TEST_ASSERT_EQUAL_UINT32(1U,mock.qei1.resets);
}
static void TestRawAndMaskedStatus(void) {
    TEST_ASSERT_TRUE(SysCtlPeripheralReady(SYSCTL_PERIPH_QEI0));
    QEIConfigure(QEI0_BASE,QEI_CONFIG_CAPTURE_A_B,UINT32_MAX);
    QEIEnable(QEI0_BASE);
    mock.qei0.raw_flags=QEI_INTERROR|QEI_INTDIR;
    mock.qei0.int_mask=QEI_INTDIR;
    TEST_ASSERT_EQUAL_HEX32(QEI_INTERROR|QEI_INTDIR,QEIIntStatus(QEI0_BASE,false));
    TEST_ASSERT_EQUAL_HEX32(QEI_INTDIR,QEIIntStatus(QEI0_BASE,true));
    QEIIntDisable(QEI0_BASE,QEI_INTDIR);
    TEST_ASSERT_EQUAL_HEX32(0U,QEIIntStatus(QEI0_BASE,true));
    QEIIntClear(QEI0_BASE,QEI_INTERROR);
    TEST_ASSERT_EQUAL_HEX32(QEI_INTDIR,QEIIntStatus(QEI0_BASE,false));
    mock.qei0.flags_after_read=QEI_INTERROR;
    (void)QEIPositionGet(QEI0_BASE);
    TEST_ASSERT_BITS_HIGH(QEI_INTERROR,QEIIntStatus(QEI0_BASE,false));
    TEST_ASSERT_EQUAL_UINT32(0U,mock.qei1.raw_flags);
}
static void TestProtectedPd7AndMaskedGpio(void) {
    const uint32_t lock=GPIO_PORTD_BASE+GPIO_O_LOCK, cr=GPIO_PORTD_BASE+GPIO_O_CR;
    TEST_ASSERT_EQUAL_HEX32(GPIO_LOCK_LOCKED,HWREG(lock));
    TEST_ASSERT_EQUAL_HEX32(0x7fU,HWREG(cr));
    HWREG(cr)|=GPIO_PIN_7; /* ignored while locked */
    TEST_ASSERT_EQUAL_HEX32(0x7fU,HWREG(cr));
    HWREG(lock)=GPIO_LOCK_KEY; HWREG(cr)|=GPIO_PIN_7;
    TEST_ASSERT_EQUAL_HEX32(0xffU,HWREG(cr));
    TEST_ASSERT_EQUAL_HEX32(GPIO_LOCK_LOCKED,HWREG(lock));
    mock.port_d.output=GPIO_PIN_2;
    GPIOPinConfigure(GPIO_PD6_PHA0); GPIOPinConfigure(GPIO_PD7_PHB0);
    GPIOPinTypeQEI(GPIO_PORTD_BASE,GPIO_PIN_6|GPIO_PIN_7);
    TEST_ASSERT_EQUAL_HEX32(GPIO_PIN_6|GPIO_PIN_7,mock.port_d.qei);
    GPIOPinTypeGPIOInput(GPIO_PORTD_BASE,GPIO_PIN_6|GPIO_PIN_7);
    TEST_ASSERT_EQUAL_HEX32(GPIO_PIN_2,mock.port_d.output);
    TEST_ASSERT_EQUAL_HEX32(GPIO_PIN_6|GPIO_PIN_7,mock.port_d.input);
    HWREG(lock)=GPIO_LOCK_KEY; HWREG(cr)&=~(uint32_t)GPIO_PIN_7;
    TEST_ASSERT_EQUAL_HEX32(0x7fU,HWREG(cr));
    mock.port_c.value=GPIO_PIN_0;
    GPIOPinWrite(GPIO_PORTC_BASE,GPIO_PIN_7,GPIO_PIN_7);
    TEST_ASSERT_EQUAL_HEX32(GPIO_PIN_0|GPIO_PIN_7,mock.port_c.value);
    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE,GPIO_PIN_4);
    TEST_ASSERT_EQUAL_HEX32(GPIO_PIN_4,mock.port_f.output);
    TEST_ASSERT_EQUAL_HEX32(0U,mock.port_c.output);
}
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(TestReadyAndResetIsolation);
    RUN_TEST(TestRawAndMaskedStatus);
    RUN_TEST(TestProtectedPd7AndMaskedGpio);
    return UNITY_END();
}
