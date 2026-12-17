import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_ID

DEPENDENCIES = ["web_server_base"]
AUTO_LOAD = ["web_server_base"]

CONF_WS_PATH = "ws_path"
CONF_WEB_PATH = "web_path"
CONF_WIREGUARD_IP = "wireguard_ip"

web_terminal_ns = cg.esphome_ns.namespace("web_terminal")
WebTerminalComponent = web_terminal_ns.class_("WebTerminalComponent", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(WebTerminalComponent),
        cv.Optional(CONF_WS_PATH, default="/serial"): cv.string,
        cv.Optional(CONF_WEB_PATH, default="/terminal"): cv.string,
        cv.Optional(CONF_WIREGUARD_IP, default=""): cv.string,
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_ws_path(config[CONF_WS_PATH]))
    cg.add(var.set_web_path(config[CONF_WEB_PATH]))
    cg.add(var.set_wireguard_ip(config[CONF_WIREGUARD_IP]))
