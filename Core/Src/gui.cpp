#include "gui.h"

#include "lvgl/lvgl.h"

extern "C" {
LV_FONT_DECLARE(lantingyuan_14);
}

class Spinner {
  public:
    lv_obj_t *spinner;
    Spinner(lv_obj_t *parent, lv_obj_t *alignBase, lv_align_t align, int32_t x_ofs, int32_t y_ofs, bool defaultVisibility) {
        spinner = lv_spinner_create(parent);
        lv_obj_set_size(spinner, 16, 16); // Set size of the spinner
        lv_obj_set_style_arc_width(spinner, 2, LV_PART_INDICATOR);
        lv_obj_set_style_arc_width(spinner, 2, LV_PART_MAIN);
        lv_obj_align_to(spinner, alignBase, align, x_ofs, y_ofs); // Align it to the right of the button
        if (defaultVisibility == false) {
            this->hide();
        }
    }
    auto show() -> void {
        lv_obj_remove_flag(spinner, LV_OBJ_FLAG_HIDDEN);
    }
    auto hide() -> void {
        lv_obj_add_flag(spinner, LV_OBJ_FLAG_HIDDEN);
    }
};

enum CheckStatus {
    CheckStatus_IDLE,
    CheckStatus_CHECKING,
    CheckStatus_FAILED,
    CheckStatus_SUCCEED,
};
struct CheckingState {
    enum CheckStatus init;
    enum CheckStatus input1;
    enum CheckStatus input2;
    enum CheckStatus input3;
    auto getIsChecking() const -> bool {
        return this->init == CheckStatus_CHECKING || this->input1 == CheckStatus_CHECKING ||
               this->input2 == CheckStatus_CHECKING || this->input3 == CheckStatus_CHECKING;
    }
};
void (*reportCheckingStatePtr)(int item, bool success) = nullptr;
auto reportCheckingState(int item, bool success) -> void {
    if (reportCheckingStatePtr != nullptr) {
        reportCheckingStatePtr(item, success);
    }
}

auto draw559() -> void {

    static const auto colorDefault = lv_color_hex(0xE0E0E0);
    static const auto colorWarning = lv_color_hex(0xfcb700);
    static const auto colorSuccess = lv_color_hex(0x00d390);
    static const auto colorError = lv_color_hex(0xff627d);

    lv_obj_set_style_text_font(lv_screen_active(), &lantingyuan_14, 0);


    static auto panel = lv_obj_create(lv_screen_active());
    lv_obj_set_style_shadow_width(panel, 16, 0);
    lv_obj_set_style_shadow_offset_y(panel, 8, 0);
    lv_obj_set_style_shadow_offset_x(panel, 4, 0);
    lv_obj_set_style_shadow_opa(panel, LV_OPA_40, 0);

    lv_obj_set_size(panel, lv_pct(70), lv_pct(90));
    lv_obj_center(panel);
    // lv_obj_set_flex_flow(panel, LV_FLEX_FLOW_COLUMN);
    // lv_obj_set_flex_align(panel, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);




    /**
     * 开机一次性
     * 0. 系统初始化(AD9959信号发生器)
     *
     * 每次上板子
     * 1. 轴角编码器板初始化配置
     * 2. 测试轴角编码器板输入1: 请扭动"方位"旋钮
     * 3. 测试轴角编码器板输入2: 请扭动"俯仰"旋钮
     * 4. 测试轴角编码器板输入3: 请扭动"炮耳轴"旋钮
     */

    static auto boardSteps = lv_obj_create(panel);
    lv_obj_set_size(boardSteps, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_align(boardSteps, LV_ALIGN_TOP_MID, 0, 100);

    lv_obj_set_flex_flow(boardSteps, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(boardSteps, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_border_width(boardSteps, 0, 0);
    // lv_obj_center(panel);

    static auto step1 = lv_obj_create(boardSteps);
    lv_obj_set_size(step1, lv_pct(70), LV_SIZE_CONTENT);
    lv_obj_align(step1, LV_ALIGN_TOP_MID, 0, 0);
    static auto step1Label = lv_label_create(step1);
    lv_label_set_text(step1Label, "轴角编码器板初始化配置");
    // lv_obj_set_size(step1Label, lv_pct(70), LV_SIZE_CONTENT);
    // lv_obj_align(step1Label, LV_ALIGN_TOP_MID, 0, 0);
    static auto step1Spinner = Spinner(step1, step1, LV_ALIGN_RIGHT_MID, 0, 0, false);

    static auto step2 = lv_obj_create(boardSteps);
    lv_obj_set_size(step2, lv_pct(70), LV_SIZE_CONTENT);
    lv_obj_align(step2, LV_ALIGN_TOP_MID, 0, 100);
    static auto step2Label = lv_label_create(step2);
    lv_label_set_text(step2Label, "测试轴角编码器板输入1: 请扭动\"方位\"旋钮");
    static auto step2Spinner = Spinner(step2, step2, LV_ALIGN_RIGHT_MID, 0, 0, false);

    static auto step3 = lv_obj_create(boardSteps);
    lv_obj_set_size(step3, lv_pct(70), LV_SIZE_CONTENT);
    lv_obj_align(step3, LV_ALIGN_TOP_MID, 0, 100);
    static auto step3Label = lv_label_create(step3);
    lv_label_set_text(step3Label, "测试轴角编码器板输入2: 请扭动\"俯仰\"旋钮");
    static auto step3Spinner = Spinner(step3, step3, LV_ALIGN_RIGHT_MID, 0, 0, false);

    static auto step4 = lv_obj_create(boardSteps);
    lv_obj_set_size(step4, lv_pct(70), LV_SIZE_CONTENT);
    lv_obj_align(step4, LV_ALIGN_TOP_MID, 0, 100);
    static auto step4Label = lv_label_create(step4);
    lv_label_set_text(step4Label, "测试轴角编码器板输入3: 请扭动\"炮耳轴\"旋钮");
    static auto step4Spinner = Spinner(step4, step4, LV_ALIGN_RIGHT_MID, 0, 0, false);





    static auto mainCheckBtn = lv_button_create(panel);
    lv_obj_align(mainCheckBtn, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_pad_hor(mainCheckBtn, 32, 0);
    lv_obj_set_style_pad_ver(mainCheckBtn, 24, 0);
    lv_obj_add_flag(mainCheckBtn, LV_OBJ_FLAG_CHECKABLE);
    lv_obj_set_height(mainCheckBtn, LV_SIZE_CONTENT);

    static auto mainCheckBtnLabel = lv_label_create(mainCheckBtn);
    lv_label_set_text(mainCheckBtnLabel, "检测");
    lv_obj_set_style_text_font(mainCheckBtnLabel, &lantingyuan_14, 0);
    lv_obj_center(mainCheckBtnLabel);


    // static auto mainCheckBtnLabelSpinner = lv_spinner_create(panel);
    // lv_obj_set_size(mainCheckBtnLabelSpinner, 16, 16); // Set size of the spinner
    // lv_obj_set_style_arc_width(mainCheckBtnLabelSpinner, 2, LV_PART_INDICATOR);
    // lv_obj_set_style_arc_width(mainCheckBtnLabelSpinner, 2, LV_PART_MAIN);
    // lv_obj_align_to(mainCheckBtnLabelSpinner, mainCheckBtn, LV_ALIGN_OUT_RIGHT_MID, 10, 0); // Align it to the right of the
    // button lv_obj_add_flag(mainCheckBtnLabelSpinner, LV_OBJ_FLAG_HIDDEN);

    static auto mainCheckBtnLabelSpinner = Spinner(panel, mainCheckBtn, LV_ALIGN_OUT_RIGHT_MID, 10, 0, false);

    static auto setCheckingState = [](const struct CheckingState &checkingState) -> void {
        switch (checkingState.init) {
            case CheckStatus_IDLE: {
                step1Spinner.hide();
                lv_obj_set_style_border_color(step1, colorDefault, 0);
            } break;
            case CheckStatus_CHECKING: {
                step1Spinner.show();
                lv_obj_set_style_border_color(step1, colorWarning, 0);
            } break;
            case CheckStatus_SUCCEED: {
                step1Spinner.hide();
                lv_obj_set_style_border_color(step1, colorSuccess, 0);
            } break;
            case CheckStatus_FAILED: {
                step1Spinner.hide();
                lv_obj_set_style_border_color(step1, colorError, 0);
            } break;
            default: {
            } break;
        }
        switch (checkingState.input1) {
            case CheckStatus_IDLE: {
                step2Spinner.hide();
                lv_obj_set_style_border_color(step2, colorDefault, 0);
            } break;
            case CheckStatus_CHECKING: {
                step2Spinner.show();
                lv_obj_set_style_border_color(step2, colorWarning, 0);
            } break;
            case CheckStatus_SUCCEED: {
                step2Spinner.hide();
                lv_obj_set_style_border_color(step2, colorSuccess, 0);
            } break;
            case CheckStatus_FAILED: {
                step2Spinner.hide();
                lv_obj_set_style_border_color(step2, colorError, 0);
            } break;
            default: {
            } break;
        }
        switch (checkingState.input2) {
            case CheckStatus_IDLE: {
                step3Spinner.hide();
                lv_obj_set_style_border_color(step3, colorDefault, 0);
            } break;
            case CheckStatus_CHECKING: {
                step3Spinner.show();
                lv_obj_set_style_border_color(step3, colorWarning, 0);
            } break;
            case CheckStatus_SUCCEED: {
                step3Spinner.hide();
                lv_obj_set_style_border_color(step3, colorSuccess, 0);
            } break;
            case CheckStatus_FAILED: {
                step3Spinner.hide();
                lv_obj_set_style_border_color(step3, colorError, 0);
            } break;
            default: {
            } break;
        }
        switch (checkingState.input3) {
            case CheckStatus_IDLE: {
                step4Spinner.hide();
                lv_obj_set_style_border_color(step4, colorDefault, 0);
            } break;
            case CheckStatus_CHECKING: {
                step4Spinner.show();
                lv_obj_set_style_border_color(step4, colorWarning, 0);
            } break;
            case CheckStatus_SUCCEED: {
                step4Spinner.hide();
                lv_obj_set_style_border_color(step4, colorSuccess, 0);
            } break;
            case CheckStatus_FAILED: {
                step4Spinner.hide();
                lv_obj_set_style_border_color(step4, colorError, 0);
            } break;
            default: {
            } break;
        }

        if (checkingState.getIsChecking()) {
            lv_label_set_text(mainCheckBtnLabel, "停止");
            mainCheckBtnLabelSpinner.show();
            lv_obj_set_state(mainCheckBtn, LV_STATE_CHECKED, true);

        } else {
            lv_label_set_text(mainCheckBtnLabel, "检测");
            mainCheckBtnLabelSpinner.hide();
            lv_obj_set_state(mainCheckBtn, LV_STATE_CHECKED, false);
        }
    };
    static auto checkingState = CheckingState{
        .init = CheckStatus_IDLE,
        .input1 = CheckStatus_IDLE,
        .input2 = CheckStatus_IDLE,
        .input3 = CheckStatus_IDLE,
    };

    reportCheckingStatePtr = [](int item, bool success) -> void {
        if (item == 0 && success == true) {
            checkingState = {
                .init = CheckStatus_SUCCEED,
                .input1 = CheckStatus_CHECKING,
                .input2 = CheckStatus_CHECKING,
                .input3 = CheckStatus_CHECKING,
            };
            setCheckingState(checkingState);
        }
        if (item == 1 && success == true) {
            checkingState.input1 = CheckStatus_SUCCEED;
            setCheckingState(checkingState);
        }
        if (item == 2 && success == true) {
            checkingState.input2 = CheckStatus_SUCCEED;
            setCheckingState(checkingState);
        }
        if (item == 3 && success == true) {
            checkingState.input3 = CheckStatus_SUCCEED;
            setCheckingState(checkingState);
        }
    };



    lv_obj_add_event_cb(
        mainCheckBtn,
        [](lv_event_t *e) {
            lv_event_code_t code = lv_event_get_code(e);

            if (code == LV_EVENT_CLICKED) {
                LV_LOG_USER("Clicked");
            } else if (code == LV_EVENT_VALUE_CHANGED) {
                LV_LOG_USER("Toggled");
                if (lv_obj_has_state(mainCheckBtn, LV_STATE_CHECKED)) {
                    checkingState = {
                        .init = CheckStatus_CHECKING,
                        .input1 = CheckStatus_IDLE,
                        .input2 = CheckStatus_IDLE,
                        .input3 = CheckStatus_IDLE,
                    };
                    setCheckingState(checkingState);
                    // lv_label_set_text(mainCheckBtnLabel, "停止");
                    // lv_obj_remove_flag(mainCheckBtnLabelSpinner, LV_OBJ_FLAG_HIDDEN);
                    // mainCheckBtnLabelSpinner.show();
                } else {
                    checkingState = {
                        .init = checkingState.init == CheckStatus_CHECKING ? CheckStatus_IDLE : checkingState.init,
                        .input1 = checkingState.input1 == CheckStatus_CHECKING ? CheckStatus_IDLE : checkingState.input1,
                        .input2 = checkingState.input2 == CheckStatus_CHECKING ? CheckStatus_IDLE : checkingState.input2,
                        .input3 = checkingState.input3 == CheckStatus_CHECKING ? CheckStatus_IDLE : checkingState.input3,
                    };

                    setCheckingState(checkingState);
                    // lv_label_set_text(mainCheckBtnLabel, "检测");
                    // lv_obj_add_flag(mainCheckBtnLabelSpinner, LV_OBJ_FLAG_HIDDEN);
                    // mainCheckBtnLabelSpinner.hide();
                }
            }
        },
        LV_EVENT_ALL, mainCheckBtnLabel
    );


    static auto testResetBtn = lv_button_create(lv_screen_active());
    static auto testResetLabel = lv_label_create(testResetBtn);
    lv_label_set_text(testResetLabel, "Test Reset");
    lv_obj_add_event_cb(
        testResetBtn,
        [](lv_event_t *e) {
            /* seems set_state won't trigger callback */
            lv_obj_set_state(mainCheckBtn, LV_STATE_CHECKED, false);
            checkingState = {
                .init = CheckStatus_IDLE,
                .input1 = CheckStatus_IDLE,
                .input2 = CheckStatus_IDLE,
                .input3 = CheckStatus_IDLE,
            };
            setCheckingState(checkingState);
            /* default is 0xE0E0E0 */
            // lv_obj_set_style_border_color(step1, lv_color_hex(0xE0E0E0), 0);
            // lv_obj_set_style_border_color(step2, lv_color_hex(0xE0E0E0), 0);
            // lv_obj_set_style_border_color(step3, lv_color_hex(0xE0E0E0), 0);
            // lv_obj_set_style_border_color(step4, lv_color_hex(0xE0E0E0), 0);
        },
        LV_EVENT_CLICKED, nullptr
    );

    static auto testSucceed1Btn = lv_button_create(lv_screen_active());
    static auto testSucceed1Label = lv_label_create(testSucceed1Btn);
    lv_obj_set_pos(testSucceed1Btn, 0, 50);
    lv_label_set_text(testSucceed1Label, "Test Succeed init");
    lv_obj_add_event_cb(testSucceed1Btn, [](lv_event_t *e) { reportCheckingState(0, true); }, LV_EVENT_CLICKED, nullptr);
    static auto testSucceed2Btn = lv_button_create(lv_screen_active());
    static auto testSucceed2Label = lv_label_create(testSucceed2Btn);
    lv_obj_set_pos(testSucceed2Btn, 0, 100);
    lv_label_set_text(testSucceed2Label, "Test Succeed input1");
    lv_obj_add_event_cb(testSucceed2Btn, [](lv_event_t *e) { reportCheckingState(1, true); }, LV_EVENT_CLICKED, nullptr);
    static auto testSucceed3Btn = lv_button_create(lv_screen_active());
    static auto testSucceed3Label = lv_label_create(testSucceed3Btn);
    lv_obj_set_pos(testSucceed3Btn, 0, 150);
    lv_label_set_text(testSucceed3Label, "Test Succeed input2");
    lv_obj_add_event_cb(testSucceed3Btn, [](lv_event_t *e) { reportCheckingState(2, true); }, LV_EVENT_CLICKED, nullptr);
    static auto testSucceed4Btn = lv_button_create(lv_screen_active());
    static auto testSucceed4Label = lv_label_create(testSucceed4Btn);
    lv_obj_set_pos(testSucceed4Btn, 0, 200);
    lv_label_set_text(testSucceed4Label, "Test Succeed input3");
    lv_obj_add_event_cb(testSucceed4Btn, [](lv_event_t *e) { reportCheckingState(3, true); }, LV_EVENT_CLICKED, nullptr);
}