import esphome.codegen as cg
from esphome.components import event
import esphome.config_validation as cv
from esphome.const import CONF_COMMAND, CONF_DEST, CONF_EVENT_TYPES, CONF_LAMBDA
from esphome.types import ConfigType

from .. import CONF_BSHDBUS_ID, BSHDBus, bshdbus_ns, register_listener

BSHDBusEvent = bshdbus_ns.class_("BSHDBusEvent", event.Event, cg.Component)


def _validate_event_types(config: ConfigType) -> ConfigType:
    if CONF_LAMBDA not in config and len(config[CONF_EVENT_TYPES]) > 1:
        raise cv.Invalid(
            f"Without a '{CONF_LAMBDA}', every frame triggers the first event type, "
            "so only one can be given",
            path=[CONF_EVENT_TYPES],
        )
    return config


CONFIG_SCHEMA = cv.All(
    event.event_schema(BSHDBusEvent)
    .extend(
        {
            cv.GenerateID(CONF_BSHDBUS_ID): cv.use_id(BSHDBus),
            cv.Required(CONF_COMMAND): cv.uint16_t,
            cv.Required(CONF_DEST): cv.uint8_t,
            cv.Required(CONF_EVENT_TYPES): cv.All(
                cv.ensure_list(cv.string_strict), cv.Length(min=1)
            ),
            cv.Optional(CONF_LAMBDA): cv.lambda_,
        }
    )
    .extend(cv.COMPONENT_SCHEMA),
    _validate_event_types,
)


async def to_code(config: ConfigType) -> None:
    var = await event.new_event(config, event_types=config[CONF_EVENT_TYPES])
    await cg.register_component(var, config)

    cg.add(var.set_command(config[CONF_COMMAND]))
    cg.add(var.set_dest(config[CONF_DEST]))
    if CONF_LAMBDA in config:
        lambda_ = await cg.process_lambda(
            config[CONF_LAMBDA],
            [(cg.std_vector.template(cg.uint8).operator("ref").operator("const"), "x")],
            return_type=cg.const_char_ptr,
        )
        cg.add(var.set_message_parser(lambda_))

    await register_listener(config[CONF_BSHDBUS_ID], var)
