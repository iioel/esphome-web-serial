import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import uart
from esphome.const import CONF_ID

DEPENDENCIES = ["uart", "web_server_base"]
AUTO_LOAD = ["web_server_base"]

CONF_WS_PATH = "ws_path"
CONF_HISTORY_PERSIST = "history_persist"
CONF_HISTORY_SIZE = "history_size"
CONF_WIREGUARD_IP = "wireguard_ip"

serial_ws_ns = cg.esphome_ns.namespace("serial_ws")
SerialWSComponent = serial_ws_ns.class_(
    "SerialWSComponent", cg.Component, uart.UARTDevice
)

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(SerialWSComponent),
            cv.Optional(CONF_WS_PATH, default="/serial"): cv.string,
            cv.Optional(CONF_HISTORY_PERSIST, default=False): cv.boolean,
            cv.Optional(CONF_HISTORY_SIZE, default=2048): cv.positive_int,
            cv.Optional(CONF_WIREGUARD_IP, default=""): cv.string,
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
    cg.add(var.set_history_persist(config[CONF_HISTORY_PERSIST]))
    cg.add(var.set_history_size(config[CONF_HISTORY_SIZE]))
    cg.add(var.set_wireguard_ip(config[CONF_WIREGUARD_IP]))
