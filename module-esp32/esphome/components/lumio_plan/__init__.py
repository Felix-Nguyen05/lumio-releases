"""One firmware for every set-up of a board: all parts are in it, and the plan that came over the wire says which of them wake, and where.

Every part is an ordinary component of ESPHome. Before any of them is set up, those the plan does not name are put to sleep for good and
their entities hidden; the others get their pins from it.
"""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_COMPONENTS, CONF_ID, CONF_PINS

CODEOWNERS = ["@Felix-Nguyen05"]
AUTO_LOAD = ["lumio_link"]

CONF_PARTS = "parts"
CONF_KIND = "kind"
CONF_THINGS = "things"
CONF_WIRE = "wire"
CONF_UARTS = "uarts"

# kind: what it is on the wire, its pins, its serial ports. fleet/vectors/modules-v1.json has the same numbers.
KINDS = {
    "sht30": (1, 2, 0),
    "bme280": (2, 2, 0),
    "bh1750": (3, 2, 0),
    "scd41": (4, 2, 0),
    "pms5003": (5, 1, 1),
    "ld2410": (6, 2, 1),
    "ds18b20": (7, 1, 0),
    "leak": (8, 1, 0),
    "ws2812": (9, 1, 0),
    "buzzer": (10, 1, 0),
    "am312": (11, 1, 0),
    "reed": (12, 1, 0),
    "touch": (13, 1, 0),
    "mosfet": (14, 1, 0),
}
SHARED = ("sht30", "bme280", "bh1750", "scd41")  # on one pair of wires

LumioPlan = cg.esphome_ns.namespace("lumio_plan").class_("LumioPlan", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(LumioPlan),
        cv.Required(CONF_PINS): cv.ensure_list(cv.int_range(0, 48)),
        cv.Required(CONF_UARTS): cv.int_range(1, 3),  # of the chip, less the one the log has; one is for the panel
        cv.Required(CONF_PARTS): cv.ensure_list(
            cv.Schema(
                {
                    cv.Required(CONF_KIND): cv.one_of(*KINDS),
                    cv.Required(CONF_COMPONENTS): cv.ensure_list(cv.use_id(cg.Component)),
                    cv.Required(CONF_THINGS): cv.ensure_list(cv.use_id(cg.EntityBase)),
                    cv.Required(CONF_WIRE): cv.lambda_,
                }
            )
        ),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_pins(config[CONF_PINS]))
    cg.add(var.set_uarts(config[CONF_UARTS] - 1))
    for part in config[CONF_PARTS]:
        code, pins, uarts = KINDS[part[CONF_KIND]]
        components = [await cg.get_variable(i) for i in part[CONF_COMPONENTS]]
        things = [await cg.get_variable(i) for i in part[CONF_THINGS]]
        wire = await cg.process_lambda(part[CONF_WIRE], [(cg.uint8.operator("const").operator("ptr"), "x")], return_type=cg.void)
        cg.add(var.add_part(code, pins, uarts, part[CONF_KIND] in SHARED, components, things, wire))
