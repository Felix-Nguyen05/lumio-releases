"""Everything the panel needs of the module goes over one UART: its things, their states, and new firmware.

It is an OTA platform because those are the only components that still run in ESPHome's safe mode. A module without Wi-Fi has no other
way back from a firmware that keeps crashing, short of a USB cable.
"""
import esphome.codegen as cg
from esphome.components import safe_mode, uart
from esphome.components.ota import BASE_OTA_SCHEMA, OTAComponent, ota_to_code
import esphome.config_validation as cv
from esphome.const import CONF_ID
from esphome.core import CORE, coroutine_with_priority
from esphome.coroutine import CoroPriority

CODEOWNERS = ["@Felix-Nguyen05"]
AUTO_LOAD = ["lumio_link", "uart"]

CONF_WIRE = "wire"
CONF_SAFE_MODE_ID = "safe_mode_id"

LumioLink = cg.esphome_ns.namespace("lumio_link").class_("LumioLink", OTAComponent, uart.UARTDevice)

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(LumioLink),
            cv.Required(CONF_WIRE): uart.CONFIG_SCHEMA,
            cv.GenerateID(CONF_SAFE_MODE_ID): cv.use_id(safe_mode.SafeModeComponent),
        }
    )
    .extend(BASE_OTA_SCHEMA)
    .extend(cv.COMPONENT_SCHEMA)
)


@coroutine_with_priority(CoroPriority.OTA_UPDATES)
async def to_code(config):
    # Not a `uart:` of its own in the YAML: that one is made after the point where safe mode turns off.
    wire = config[CONF_WIRE]
    await uart.to_code(wire)
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_uart_parent(await cg.get_variable(wire[CONF_ID])))
    CORE.register_controller(var)
    await ota_to_code(var, config)
    cg.add(var.set_safe_mode(await cg.get_variable(config[CONF_SAFE_MODE_ID])))
