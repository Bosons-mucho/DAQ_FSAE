#include "dashboard.h"

#include "gt911.h"
#include "gui.h"
#include "lcd.h"

extern I2C_HandleTypeDef hi2c4;

#define DASHBOARD_PICTURE_INDEX       0U
#define CALIBRATION_PICTURE_INDEX     35U
#define INS_STATE_PICTURE_INDEX       36U
#define ENTRY_PICTURE_INDEX           37U
#define RPM_FIRST_PICTURE_INDEX       1U
#define RPM_FRAME_COUNT               34U
#define RPM_IMAGE_X                   0U
#define RPM_IMAGE_Y                   0U
#define RPM_DEMO_HALF_PERIOD_MS       2000U
#define RPM_DEMO_MIN                  3000U
#define RPM_DEMO_MAX                  11000U
#define PAGE_SWITCH_LOCKOUT_MS        1000U
#define TOUCH_STARTUP_IGNORE_MS       1000U
#define TOUCH_RELEASE_TIMEOUT_MS      250U
#define SWIPE_MIN_DISTANCE            120U
#define ENTRY_PAGE_HOLD_MS            3000U
#define CALIBRATION_PAGE_NUMBER       1U
#define CALIBRATION_REFRESH_MS        100U
#define CALIBRATION_RAW_X             123U
#define CALIBRATION_MILLIVOLTS_X      243U
#define CALIBRATION_LENGTH_X          341U
#define CALIBRATION_VALUES_Y          111U
#define CALIBRATION_VALUES_WIDTH      266U
#define CALIBRATION_VALUES_HEIGHT     32U
#define SHOCK_MIN_MILLIVOLTS          194
#define SHOCK_MAX_MILLIVOLTS          3298
#define SHOCK_MIN_LENGTH_MM           174U
#define SHOCK_MAX_LENGTH_MM           225U

/* Add future full-screen default pages to this table in display order. */
static const uint16_t default_page_picture_indices[] =
{
    DASHBOARD_PICTURE_INDEX,
    CALIBRATION_PICTURE_INDEX,
    INS_STATE_PICTURE_INDEX
};

#define DEFAULT_PAGE_COUNT ((uint8_t)(sizeof(default_page_picture_indices) / \
                                      sizeof(default_page_picture_indices[0])))

/* Frame anchors supplied by the dashboard artwork. The values outside the
 * confirmed 3k..10k anchors are explicit so they can be retuned independently. */
static const uint16_t rpm_for_frame[RPM_FRAME_COUNT] =
{
     500U, 1000U, 1500U, 2000U, 2500U,
    3000U, 3250U, 3500U, 3750U, 4000U,
    4333U, 4667U, 5000U, 5333U, 5667U,
    6000U, 6333U, 6667U, 7000U, 7250U,
    7500U, 7750U, 8000U, 8333U, 8667U,
    9000U, 9250U, 9500U, 9750U, 10000U,
    10200U, 10400U, 10600U, 11000U
};

static uint32_t dashboard_start_ms;
static uint32_t dashboard_demo_rpm;
static uint8_t dashboard_frame = 0xFFU;
static volatile uint8_t dashboard_touch_pending;
static uint8_t dashboard_current_page;
static uint8_t dashboard_contact_active;
static uint32_t dashboard_page_switch_lock_until;
static uint32_t dashboard_touch_enable_ms;
static uint32_t dashboard_press_start_ms;
static uint16_t dashboard_press_x;
static uint16_t dashboard_press_y;
static uint16_t dashboard_contact_last_x;
static uint16_t dashboard_contact_last_y;
static uint32_t dashboard_last_press_record_ms;
static uint8_t dashboard_rpm_enabled;
static volatile int16_t dashboard_ads_raw;
static volatile int16_t dashboard_ads_millivolts;
static volatile uint8_t dashboard_ads_valid;
static volatile uint8_t dashboard_ads_sequence;
static uint8_t dashboard_calibration_dirty;
static uint32_t dashboard_calibration_last_refresh_ms;

/* Live debugger diagnostics. These are intentionally global and volatile so
 * STM32CubeIDE Expressions can show the complete page/touch history. */
volatile uint16_t dashboard_debug_last_picture;
volatile uint32_t dashboard_debug_touch_records;
volatile uint32_t dashboard_debug_completed_taps;
volatile uint32_t dashboard_debug_double_taps;
volatile uint32_t dashboard_debug_page_switches;
volatile uint32_t dashboard_debug_swipes;
volatile int8_t dashboard_debug_last_swipe_direction;
volatile uint32_t dashboard_debug_rejected_rpm_pictures;
volatile uint16_t dashboard_calibration_picture_index;

static void Dashboard_NextPage(void);
static void Dashboard_PreviousPage(void);
static uint16_t Dashboard_AbsoluteDifference(uint16_t a, uint16_t b);

static void Dashboard_FormatUnsigned(char *text, uint8_t capacity, uint32_t value)
{
    uint8_t length = 0U;
    uint8_t index;
    char swap;

    do
    {
        text[length++] = (char)('0' + (value % 10U));
        value /= 10U;
    }
    while ((value != 0U) && (length < (capacity - 1U)));

    text[length] = '\0';
    for (index = 0U; index < (length / 2U); index++)
    {
        swap = text[index];
        text[index] = text[length - 1U - index];
        text[length - 1U - index] = swap;
    }
}

static uint16_t Dashboard_MapShockLength(int16_t millivolts)
{
    int32_t scaled;

    if (millivolts <= SHOCK_MIN_MILLIVOLTS)
    {
        return SHOCK_MIN_LENGTH_MM;
    }
    if (millivolts >= SHOCK_MAX_MILLIVOLTS)
    {
        return SHOCK_MAX_LENGTH_MM;
    }

    scaled = ((int32_t)millivolts - SHOCK_MIN_MILLIVOLTS) *
             (SHOCK_MAX_LENGTH_MM - SHOCK_MIN_LENGTH_MM);
    return (uint16_t)(SHOCK_MIN_LENGTH_MM +
                      ((scaled + ((SHOCK_MAX_MILLIVOLTS -
                                   SHOCK_MIN_MILLIVOLTS) / 2)) /
                       (SHOCK_MAX_MILLIVOLTS - SHOCK_MIN_MILLIVOLTS)));
}

static void Dashboard_DrawCalibrationValues(void)
{
    char raw_text[6];
    char millivolts_text[5];
    char length_text[4];
    int32_t raw = dashboard_ads_raw;
    int32_t millivolts = dashboard_ads_millivolts;
    uint16_t length_mm = Dashboard_MapShockLength((int16_t)millivolts);

    if (dashboard_ads_valid == 0U)
    {
        raw = 0;
        millivolts = 0;
        length_mm = SHOCK_MIN_LENGTH_MM;
    }
    if (raw < 0)
    {
        raw = 0;
    }
    if (millivolts < 0)
    {
        millivolts = 0;
    }
    if (millivolts > 9999)
    {
        millivolts = 9999;
    }

    Dashboard_FormatUnsigned(raw_text, sizeof(raw_text), (uint32_t)raw);
    Dashboard_FormatUnsigned(millivolts_text, sizeof(millivolts_text),
                             (uint32_t)millivolts);
    Dashboard_FormatUnsigned(length_text, sizeof(length_text), length_mm);

    /* Page 35 remains decoded in Layer1 after Dashboard_DrawPicture(). Restore
     * only its clean value strip, avoiding repeated serial-flash JPEG decodes. */
    Restore_Cached_Image_Region(CALIBRATION_RAW_X,
                                CALIBRATION_VALUES_Y,
                                CALIBRATION_VALUES_WIDTH,
                                CALIBRATION_VALUES_HEIGHT);
    Display_Gajraj_Digits_16x32(CALIBRATION_RAW_X,
                                CALIBRATION_VALUES_Y,
                                raw_text);
    Display_Gajraj_Digits_16x32(CALIBRATION_MILLIVOLTS_X,
                                CALIBRATION_VALUES_Y,
                                millivolts_text);
    Display_Gajraj_Digits_16x32(CALIBRATION_LENGTH_X,
                                CALIBRATION_VALUES_Y,
                                length_text);
}

static uint8_t Dashboard_IsValidRpmPicture(uint16_t picture)
{
    return ((picture >= RPM_FIRST_PICTURE_INDEX) &&
            (picture < (RPM_FIRST_PICTURE_INDEX + RPM_FRAME_COUNT))) ? 1U : 0U;
}

static void Dashboard_FinishContact(uint32_t now)
{
    uint16_t delta_x = Dashboard_AbsoluteDifference(dashboard_press_x,
                                                    dashboard_contact_last_x);
    uint16_t delta_y = Dashboard_AbsoluteDifference(dashboard_press_y,
                                                    dashboard_contact_last_y);

    dashboard_contact_active = 0U;
    /* Reliable fallback for this panel: any sufficiently large movement is
     * one swipe and advances exactly one page. The cooldown prevents a single
     * physical contact from advancing more than once. */
    if (((delta_x >= SWIPE_MIN_DISTANCE) ||
         (delta_y >= SWIPE_MIN_DISTANCE)) &&
        ((int32_t)(now - dashboard_page_switch_lock_until) >= 0))
    {
        dashboard_debug_swipes++;
        dashboard_debug_last_swipe_direction = 1;
        Dashboard_NextPage();
    }
}

static void Dashboard_DrawPicture(uint16_t picture, uint16_t x, uint16_t y)
{
    dashboard_debug_last_picture = picture;
    Dis_Image_Mix(picture, x, y);
}

static uint16_t Dashboard_AbsoluteDifference(uint16_t a, uint16_t b)
{
    return (a >= b) ? (uint16_t)(a - b) : (uint16_t)(b - a);
}

static void Dashboard_ShowCurrentPage(void)
{
    /* Change the RPM permission before issuing the blocking page draw. */
    dashboard_rpm_enabled = (dashboard_current_page == 0U) ? 1U : 0U;
    Dashboard_DrawPicture(default_page_picture_indices[dashboard_current_page],
                          0U,
                          0U);
    if (dashboard_current_page == CALIBRATION_PAGE_NUMBER)
    {
        dashboard_calibration_dirty = 1U;
    }
    dashboard_frame = 0xFFU;
}

static void Dashboard_NextPage(void)
{
    dashboard_debug_page_switches++;
    dashboard_current_page++;
    if (dashboard_current_page >= DEFAULT_PAGE_COUNT)
    {
        dashboard_current_page = 0U;
    }
    Dashboard_ShowCurrentPage();
    dashboard_page_switch_lock_until = HAL_GetTick() + PAGE_SWITCH_LOCKOUT_MS;
}

static void Dashboard_PreviousPage(void)
{
    dashboard_debug_page_switches++;
    if (dashboard_current_page == 0U)
    {
        dashboard_current_page = DEFAULT_PAGE_COUNT - 1U;
    }
    else
    {
        dashboard_current_page--;
    }
    Dashboard_ShowCurrentPage();
    dashboard_page_switch_lock_until = HAL_GetTick() + PAGE_SWITCH_LOCKOUT_MS;
}

static uint8_t Dashboard_MapRpmToFrame(uint32_t rpm)
{
    uint8_t frame;

    if (rpm <= rpm_for_frame[0])
    {
        return 0U;
    }

    for (frame = 0U; frame < (RPM_FRAME_COUNT - 1U); frame++)
    {
        uint32_t midpoint = ((uint32_t)rpm_for_frame[frame] +
                             (uint32_t)rpm_for_frame[frame + 1U]) / 2U;
        if (rpm < midpoint)
        {
            return frame;
        }
    }

    return RPM_FRAME_COUNT - 1U;
}

static uint32_t Dashboard_CalculateDemoRpm(uint32_t now)
{
    uint32_t phase = (now - dashboard_start_ms) % (RPM_DEMO_HALF_PERIOD_MS * 2U);
    uint32_t range = RPM_DEMO_MAX - RPM_DEMO_MIN;

    if (phase <= RPM_DEMO_HALF_PERIOD_MS)
    {
        return RPM_DEMO_MIN + ((range * phase) / RPM_DEMO_HALF_PERIOD_MS);
    }

    phase -= RPM_DEMO_HALF_PERIOD_MS;
    return RPM_DEMO_MAX - ((range * phase) / RPM_DEMO_HALF_PERIOD_MS);
}

HAL_StatusTypeDef Dashboard_Init(void)
{
    HAL_StatusTypeDef touch_status;

    LCD_Init();
    Set_Backlight(0U);
    Display_OFF();
    dashboard_calibration_picture_index = CALIBRATION_PICTURE_INDEX;
    Dashboard_DrawPicture(ENTRY_PICTURE_INDEX, 0U, 0U);
    Display_ON();
    Set_Backlight(100U);
    HAL_Delay(ENTRY_PAGE_HOLD_MS);
    Dashboard_DrawPicture(DASHBOARD_PICTURE_INDEX, 0U, 0U);

    touch_status = GT911_Init(&hi2c4);
    dashboard_start_ms = HAL_GetTick();
    dashboard_demo_rpm = RPM_DEMO_MIN;
    dashboard_frame = 0xFFU;
    dashboard_touch_pending = 0U;
    dashboard_current_page = 0U;
    dashboard_contact_active = 0U;
    dashboard_page_switch_lock_until = 0U;
    dashboard_touch_enable_ms = dashboard_start_ms + TOUCH_STARTUP_IGNORE_MS;
    dashboard_press_start_ms = 0U;
    dashboard_last_press_record_ms = 0U;
    dashboard_rpm_enabled = 1U;
    dashboard_ads_raw = 0;
    dashboard_ads_millivolts = 0;
    dashboard_ads_valid = 0U;
    dashboard_ads_sequence = 0U;
    dashboard_calibration_dirty = 1U;
    dashboard_calibration_last_refresh_ms = 0U;
    dashboard_debug_touch_records = 0U;
    dashboard_debug_completed_taps = 0U;
    dashboard_debug_double_taps = 0U;
    dashboard_debug_page_switches = 0U;
    dashboard_debug_swipes = 0U;
    dashboard_debug_last_swipe_direction = 0;
    dashboard_debug_rejected_rpm_pictures = 0U;
    return touch_status;
}

void Dashboard_Task(void)
{
    uint8_t requested_frame;

    uint32_t now = HAL_GetTick();

    dashboard_demo_rpm = Dashboard_CalculateDemoRpm(now);
    requested_frame = Dashboard_MapRpmToFrame(dashboard_demo_rpm);

    if ((dashboard_current_page == CALIBRATION_PAGE_NUMBER) &&
        (dashboard_calibration_dirty != 0U) &&
        ((now - dashboard_calibration_last_refresh_ms) >=
         CALIBRATION_REFRESH_MS))
    {
        dashboard_calibration_dirty = 0U;
        dashboard_calibration_last_refresh_ms = now;
        Dashboard_DrawCalibrationValues();
    }

    if ((dashboard_rpm_enabled != 0U) &&
        (dashboard_current_page == 0U) &&
        (dashboard_touch_pending == 0U) &&
        (dashboard_contact_active == 0U) &&
        (requested_frame != dashboard_frame))
    {
        uint16_t requested_picture;

        dashboard_frame = requested_frame;
        requested_picture = (uint16_t)(RPM_FIRST_PICTURE_INDEX + dashboard_frame);
        if (Dashboard_IsValidRpmPicture(requested_picture) != 0U)
        {
            dashboard_debug_last_picture = requested_picture;
            Dis_Image_Mix_Clipped(requested_picture,
                                  RPM_IMAGE_X,
                                  RPM_IMAGE_Y,
                                  1024U,
                                  242U);
        }
        else
        {
            dashboard_debug_rejected_rpm_pictures++;
        }
    }

    if (dashboard_touch_pending != 0U)
    {
        GT911_Touch touch;
        dashboard_touch_pending = 0U;
        if ((GT911_ReadTouch(&touch) == HAL_OK) && (touch.updated != 0U))
        {
            dashboard_debug_touch_records++;
            if ((int32_t)(now - dashboard_touch_enable_ms) < 0)
            {
                dashboard_contact_active = 0U;
            }
            else if (touch.pressed != 0U)
            {
                /* Record only the first report belonging to this contact. */
                if (dashboard_contact_active == 0U)
                {
                    dashboard_contact_active = 1U;
                    dashboard_press_start_ms = now;
                    dashboard_press_x = touch.x;
                    dashboard_press_y = touch.y;
                    dashboard_contact_last_x = touch.x;
                    dashboard_contact_last_y = touch.y;
                }
                else
                {
                    dashboard_contact_last_x = touch.x;
                    dashboard_contact_last_y = touch.y;
                }
                dashboard_last_press_record_ms = now;
            }
            else if (dashboard_contact_active != 0U)
            {
                Dashboard_FinishContact(now);
            }
        }
    }

    /* This panel/GT911 configuration interrupts for coordinate updates but
     * does not provide a falling-edge interrupt for release. A quiet interval
     * after the last coordinate record therefore marks finger-up. */
    if ((dashboard_contact_active != 0U) &&
        ((now - dashboard_last_press_record_ms) >= TOUCH_RELEASE_TIMEOUT_MS))
    {
        Dashboard_FinishContact(now);
    }

}

void Dashboard_TouchInterrupt(void)
{
    dashboard_touch_pending = 1U;
}

void Dashboard_SetADS1115Data(int16_t raw_value,
                              int16_t millivolts,
                              uint8_t valid,
                              uint8_t sequence)
{
    dashboard_ads_raw = raw_value;
    dashboard_ads_millivolts = millivolts;
    dashboard_ads_valid = valid;
    dashboard_ads_sequence = sequence;
    dashboard_calibration_dirty = 1U;
}

uint32_t Dashboard_GetDemoRpm(void)
{
    return dashboard_demo_rpm;
}

uint8_t Dashboard_GetRpmFrame(void)
{
    return (uint8_t)(dashboard_frame + 1U);
}
