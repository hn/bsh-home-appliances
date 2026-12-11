import esphome.codegen as cg
from esphome.components import sensor
import esphome.config_validation as cv
from esphome.const import CONF_COMMAND, CONF_DEST, CONF_ID, CONF_LAMBDA, CONF_SENSORS
from esphome.types import ConfigType

from .. import CONF_BSHDBUS_ID, BSHDBus, bshdbus_ns, register_listener

BSHDBusSensor = bshdbus_ns.class_("BSHDBusSensor", cg.Component)
BSHDBusSensorSub = bshdbus_ns.class_("BSHDBusSubSensor", sensor.Sensor)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(BSHDBusSensor),
        cv.GenerateID(CONF_BSHDBUS_ID): cv.use_id(BSHDBus),
        cv.Required(CONF_COMMAND): cv.uint16_t,
        cv.Required(CONF_DEST): cv.uint8_t,
        cv.Required(CONF_SENSORS): cv.ensure_list(
            sensor.sensor_schema().extend(
                {
                    cv.GenerateID(): cv.declare_id(BSHDBusSensorSub),
                    cv.Required(CONF_LAMBDA): cv.lambda_,
                }
            )
        ),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config: ConfigType) -> None:
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    cg.add(var.set_command(config[CONF_COMMAND]))
    cg.add(var.set_dest(config[CONF_DEST]))
    sensors = []
    for conf in config[CONF_SENSORS]:
        sens = await sensor.new_sensor(conf)
        lambda_ = await cg.process_lambda(
            conf[CONF_LAMBDA],
            [(cg.std_vector.template(cg.uint8).operator("ref").operator("const"), "x")],
            return_type=cg.optional.template(cg.float_),
        )
        cg.add(sens.set_message_parser(lambda_))
        sensors.append(sens)
    storage = cg.static_buffer(
        config[CONF_ID], BSHDBusSensorSub.operator("ptr"), len(sensors)
    )
    cg.add(var.set_sensors(storage, sensors))

    await register_listener(config[CONF_BSHDBUS_ID], var)
