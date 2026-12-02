import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import i2c
from esphome.const import CONF_ID

lunos_ns = cg.esphome_ns.namespace("lunos_dac_fan")
LunosDACFan = lunos_ns.class_("LunosDACFan", cg.Component, i2c.I2CDevice)

CONF_BOOT_SPEED = "boot_speed"
CONF_BOOT_OSCILLATION = "boot_oscillation"
CONF_BOOT_PRESET = "boot_preset"
