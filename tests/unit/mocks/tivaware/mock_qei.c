#include "mock_tivaware.h"
#include "mock_hwreg.h"
#include "driverlib/qei.h"
#include "inc/hw_memmap.h"
#include "inc/hw_qei.h"
#include "unity.h"

static MockQei *ReadyQei(uint32_t base) {
    MockQei *q = MockTivaware_Qei(base);
    TEST_ASSERT_TRUE(q->ready && q->polls > q->ready_after);
    return q;
}
static void Record(MockEvent event, uint32_t base, uint32_t value) {
    MockTivaware_RecordGpio(event, base, 0U, value);
}
static uint32_t Control(uint32_t base) {
    return MockHwreg_Read(base + QEI_O_CTL);
}

void MockQei_ResetPeripheral(uint32_t base) {
    MockQei *q = ReadyQei(base);
    q->resets++;
    Record(MOCK_QEI_RESET, base, q->resets);
    if (!q->reset_stuck) {
        MockHwreg_Write(base + QEI_O_CTL, 0U);
        q->position = 0U;
        q->max_position = 0U;
        q->config = 0U;
        q->raw_flags = 0U;
        q->int_mask = 0U;
    }
    if (q->reset_not_ready) {
        q->ready = false;
    }
}
void MockQei_Advance(uint32_t base, int32_t delta) {
    MockQei *q = ReadyQei(base);
    TEST_ASSERT_BITS_HIGH(QEI_CTL_ENABLE, Control(base));
    TEST_ASSERT_EQUAL_UINT32(UINT32_MAX, q->max_position);
    q->position += (uint32_t)delta;
}
void QEIEnable(uint32_t base) {
    MockQei *q = ReadyQei(base);
    if (!q->enable_stuck) {
        MockHwreg_Write(base + QEI_O_CTL, Control(base) | QEI_CTL_ENABLE);
    }
    Record(MOCK_QEI_ENABLE, base, 0U);
}
void QEIDisable(uint32_t base) {
    (void)ReadyQei(base);
    /* TM4C123: only a peripheral reset clears ENABLE. */
    Record(MOCK_QEI_DISABLE, base, 0U);
}
void QEIConfigure(uint32_t base, uint32_t config, uint32_t max_position) {
    MockQei *q = ReadyQei(base);
    TEST_ASSERT_BITS_LOW(QEI_CTL_ENABLE, Control(base));
    q->config = config;
    q->max_position = max_position;
    MockHwreg_Write(base + QEI_O_CTL, config);
    Record(MOCK_QEI_CONFIG, base, config);
}
void QEIPositionSet(uint32_t base, uint32_t position) {
    MockQei *q = ReadyQei(base);
    q->position = position;
    Record(MOCK_QEI_POSITION_SET, base, position);
}
uint32_t QEIPositionGet(uint32_t base) {
    MockQei *q = ReadyQei(base);
    TEST_ASSERT_BITS_HIGH(QEI_CTL_ENABLE, Control(base));
    q->reads++;
    q->raw_flags |= q->flags_after_read;
    Record(MOCK_QEI_POSITION_GET, base, q->position);
    return q->position;
}
void QEIVelocityDisable(uint32_t base) {
    (void)ReadyQei(base);
    MockHwreg_Write(base + QEI_O_CTL, Control(base) & ~(uint32_t)QEI_CTL_VELEN);
    Record(MOCK_QEI_VELOCITY_DISABLE, base, 0U);
}
void QEIIntDisable(uint32_t base, uint32_t flags) {
    ReadyQei(base)->int_mask &= ~flags;
    Record(MOCK_QEI_INT_DISABLE, base, flags);
}
void QEIIntClear(uint32_t base, uint32_t flags) {
    ReadyQei(base)->raw_flags &= ~flags;
    Record(MOCK_QEI_INT_CLEAR, base, flags);
}
uint32_t QEIIntStatus(uint32_t base, bool masked) {
    const MockQei *q = ReadyQei(base);
    uint32_t flags = masked ? q->raw_flags & q->int_mask : q->raw_flags;
    Record(MOCK_QEI_INT_STATUS, base, flags);
    return flags;
}
