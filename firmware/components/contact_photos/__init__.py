"""Contact photos from Home Assistant (VoIP Stack, Contacts) for the photo picker.

The links come from the VoIP Stack LDAP phonebook, the pictures from Home Assistant itself.
ldap_protocol.*, photo_http.h and ../phone_client come unmodified from the projects by
n-IA-hane (v2026.12.2, MIT, see ../LICENSE-n-IA-hane).
"""

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import automation
from esphome.components import esp32, socket
from esphome.const import CONF_ID, CONF_PASSWORD, CONF_PORT, CONF_USERNAME

DEPENDENCIES = ["esp32", "lvgl", "network", "psram"]
AUTO_LOAD = ["phone_client"]
CONF_HOST = "host"
CONF_ON_UPDATE = "on_update"
CONF_BASE_DN = "base_dn"
CONF_PHOTO_PORT = "photo_port"

ContactPhotos = cg.esphome_ns.namespace("contact_photos").class_("ContactPhotos", cg.Component)

CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(ContactPhotos),
    cv.Required(CONF_HOST): cv.All(cv.string_strict, cv.Length(min=1, max=253)),
    cv.Optional(CONF_PORT, default=1389): cv.port,
    cv.Optional(CONF_PHOTO_PORT, default=8123): cv.port,
    cv.Required(CONF_USERNAME): cv.All(cv.string_strict, cv.Length(min=1, max=64)),
    cv.Required(CONF_PASSWORD): cv.sensitive(cv.All(cv.string_strict, cv.Length(min=1, max=256))),
    cv.Optional(CONF_BASE_DN, default="ou=phonebook,dc=voip"): cv.string_strict,
    cv.Optional(CONF_ON_UPDATE): automation.validate_automation(single=True),
}).extend(cv.COMPONENT_SCHEMA)

FINAL_VALIDATE_SCHEMA = socket.consume_sockets(1, "contact_photos")


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_server(config[CONF_HOST], config[CONF_PORT], config[CONF_PHOTO_PORT]))
    cg.add(var.set_account(config[CONF_USERNAME], config[CONF_PASSWORD], config[CONF_BASE_DN]))
    if on_update := config.get(CONF_ON_UPDATE):
        await automation.build_automation(var.get_update_trigger(), [], on_update)
    # Worker task stack in PSRAM: the draw buffer needs the internal memory.
    esp32.add_idf_sdkconfig_option("CONFIG_FREERTOS_TASK_CREATE_ALLOW_EXT_MEM", True)
    esp32.include_builtin_idf_component("http_parser")
    esp32.add_idf_component(name="espressif/esp_jpeg", ref="1.3.2")
