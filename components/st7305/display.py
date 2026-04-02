"""ESPHome ST7305 Display Component for Osprey Optoelectronics 2.9" TFT."""

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import pins
from esphome.components import display, spi
from esphome.const import (
    CONF_DC_PIN,
    CONF_ID,
    CONF_LAMBDA,
    CONF_RESET_PIN,
    CONF_UPDATE_INTERVAL,
)

CODEOWNERS = ["@skaimid"]
DEPENDENCIES = ["spi"]
AUTO_LOAD = ["display"]

CONF_TE_PIN = "te_pin"
CONF_COL_START = "col_start"
CONF_COL_END = "col_end"
CONF_ROW_START = "row_start"
CONF_ROW_END = "row_end"
CONF_GATE_LINES = "gate_lines"

st7305_ns = cg.esphome_ns.namespace("st7305")
ST7305 = st7305_ns.class_(
    "ST7305",
    display.DisplayBuffer,
    spi.SPIDevice,
)

CONFIG_SCHEMA = cv.All(
    display.FULL_DISPLAY_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(ST7305),
            cv.Required(CONF_DC_PIN): pins.gpio_output_pin_schema,
            cv.Optional(CONF_RESET_PIN): pins.gpio_output_pin_schema,
            cv.Optional(CONF_TE_PIN): pins.internal_gpio_input_pin_schema,
            cv.Optional(CONF_UPDATE_INTERVAL, default="1s"): cv.update_interval,
            cv.Optional(CONF_COL_START, default=0x17): cv.hex_uint8_t,
            cv.Optional(CONF_COL_END, default=0x24): cv.hex_uint8_t,
            cv.Optional(CONF_ROW_START, default=0x00): cv.hex_uint8_t,
            cv.Optional(CONF_ROW_END, default=0xBF): cv.hex_uint8_t,
            cv.Optional(CONF_GATE_LINES, default=0x60): cv.hex_uint8_t,
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(spi.spi_device_schema(cs_pin_required=True)),
)


async def to_code(config):
    """Generate C++ code from configuration."""
    var = cg.new_Pvariable(config[CONF_ID])

    await display.register_display(var, config)
    await spi.register_spi_device(var, config)

    dc_pin = await cg.gpio_pin_expression(config[CONF_DC_PIN])
    cg.add(var.set_dc_pin(dc_pin))

    if reset_config := config.get(CONF_RESET_PIN):
        reset_pin = await cg.gpio_pin_expression(reset_config)
        cg.add(var.set_reset_pin(reset_pin))

    if te_config := config.get(CONF_TE_PIN):
        te_pin = await cg.gpio_pin_expression(te_config)
        cg.add(var.set_te_pin(te_pin))

    cg.add(var.set_col_start(config[CONF_COL_START]))
    cg.add(var.set_col_end(config[CONF_COL_END]))
    cg.add(var.set_row_start(config[CONF_ROW_START]))
    cg.add(var.set_row_end(config[CONF_ROW_END]))
    cg.add(var.set_gate_lines(config[CONF_GATE_LINES]))

    if lambda_config := config.get(CONF_LAMBDA):
        lambda_ = await cg.process_lambda(
            lambda_config, [(display.DisplayRef, "it")], return_type=cg.void
        )
        cg.add(var.set_writer(lambda_))
