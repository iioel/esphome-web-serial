import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import uart
from esphome.const import CONF_ID

DEPENDENCIES = ["uart", "web_server_base"]
AUTO_LOAD = ["web_server_base"]

CONF_WS_PATH = "ws_path"

serial_ws_ns = cg.esphome_ns.namespace("serial_ws")
SerialWSComponent = serial_ws_ns.class_(
    "SerialWSComponent", cg.Component, uart.UARTDevice
)

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(SerialWSComponent),
            cv.Optional(CONF_WS_PATH, default="/serial"): cv.string,
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(uart.UART_DEVICE_SCHEMA)
)


async def to_code(config):
    cg.add_library("LittleFS", None)
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)
    cg.add(var.set_ws_path(config[CONF_WS_PATH]))
