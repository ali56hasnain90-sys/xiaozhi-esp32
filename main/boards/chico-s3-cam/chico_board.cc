#include "wifi_board.h"
#include "audio_codecs/no_audio_codec.h"
#include "display/lcd_display.h"
#include "application.h"
#include "button.h"
#include "config.h"
#include "mcp_server.h"
#include "chico_emo_bridge.h"

#include <esp_lcd_panel_vendor.h>
#include <driver/spi_common.h>

class ChicoS3CamBoard : public WifiBoard {
private:
    Button boot_button_;
    LcdDisplay* display_;

    void InitializeSpi() {
        spi_bus_config_t buscfg = {};
        buscfg.mosi_io_num = DISPLAY_SPI_MOSI_PIN;
        buscfg.miso_io_num = GPIO_NUM_NC;
        buscfg.sclk_io_num = DISPLAY_SPI_SCLK_PIN;
        buscfg.quadwp_io_num = GPIO_NUM_NC;
        buscfg.quadhd_io_num = GPIO_NUM_NC;
        buscfg.max_transfer_sz = DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(uint16_t);
        ESP_ERROR_CHECK(spi_bus_initialize(DISPLAY_SPI_HOST, &buscfg, SPI_DMA_CH_AUTO));
    }

    void InitializeDisplay() {
        esp_lcd_panel_io_handle_t panel_io = nullptr;
        esp_lcd_panel_handle_t panel = nullptr;
        esp_lcd_panel_io_spi_config_t io_config = {};
        io_config.cs_gpio_num = DISPLAY_SPI_CS_PIN;
        io_config.dc_gpio_num = DISPLAY_DC_PIN;
        io_config.spi_mode = 0;
        io_config.pclk_hz = 40 * 1000 * 1000;
        io_config.trans_queue_depth = 10;
        io_config.lcd_cmd_bits = 8;
        io_config.lcd_param_bits = 8;
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(DISPLAY_SPI_HOST, &io_config, &panel_io));

        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.reset_gpio_num = DISPLAY_RST_PIN;
        panel_config.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR;
        panel_config.bits_per_pixel = 16;
        ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(panel_io, &panel_config, &panel));
        esp_lcd_panel_reset(panel);
        esp_lcd_panel_init(panel);
        esp_lcd_panel_disp_on_off(panel, true);

        display_ = new SpiLcdDisplay(panel_io, panel, DISPLAY_WIDTH, DISPLAY_HEIGHT,
                                     DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y, true, false, false);
    }

    void InitializeChicoMcpTools() {
        auto& mcp = McpServer::GetInstance();
        mcp.AddTool("chico_action",
            "Control Chico robot facial expression and body gesture. "
            "mood: happy, love, sad, angry, surprised, sleepy, dizzy, neutral. "
            "gesture: nod, shake_head, dance, walk_forward, stop.",
            PropertyList({
                Property("mood", kPropertyTypeString),
                Property("gesture", kPropertyTypeString)
            }),
            [](const PropertyList& properties) -> ReturnValue {
                std::string mood = properties["mood"].value<std::string>();
                std::string gesture = properties["gesture"].value<std::string>();
                EmoMood m = MOOD_NEUTRAL;
                int overlay = 0;
                if (mood == "happy") { m = MOOD_HAPPY; overlay = 3; }
                else if (mood == "love") { m = MOOD_LOVE; overlay = 1; }
                else if (mood == "sad") { m = MOOD_SAD; }
                else if (mood == "angry") { m = MOOD_ANGRY; }
                else if (mood == "surprised") { m = MOOD_SURPRISED; overlay = 2; }
                else if (mood == "sleepy") { m = MOOD_SLEEPY; overlay = 4; }
                else if (mood == "dizzy") { m = MOOD_DIZZY; overlay = 2; }

                ChicoEmoBridge::GetInstance().SetExpression(m, overlay, gesture.c_str());
                return "Chico performed " + mood + " and " + gesture;
            });
    }

public:
    ChicoS3CamBoard() : boot_button_(BOOT_BUTTON_GPIO) {
        InitializeSpi();
        InitializeDisplay();
        ChicoEmoBridge::GetInstance().Init();
        InitializeChicoMcpTools();

        boot_button_.OnClick([this]() {
            auto& app = Application::GetInstance();
            if (app.GetDeviceState() == kDeviceStateStarting && !WifiStation::GetInstance().IsConnected()) {
                ResetWifiConfiguration();
            }
            app.ToggleChatState();
        });
    }

    virtual AudioCodec* GetAudioCodec() override {
        static NoAudioCodecSimplex audio_codec(AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
            AUDIO_I2S_GPIO_BCLK, AUDIO_I2S_GPIO_WS, AUDIO_I2S_GPIO_DOUT,
            AUDIO_I2S_GPIO_BCLK, AUDIO_I2S_GPIO_WS, AUDIO_I2S_GPIO_DIN);
        return &audio_codec;
    }

    virtual Display* GetDisplay() override {
        return display_;
    }
};

DECLARE_BOARD(ChicoS3CamBoard);
