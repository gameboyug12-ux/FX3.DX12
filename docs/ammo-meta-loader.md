# AmmoMetaLoader
Dedicated parser for FX3 custom ammo.meta format: multiple <caliber.name="...",id=N> records, model.cfg count/format, .paths entries (OBJ path + role), and <names> variant entries with level.
It validates declared model count against parsed paths and transactionally replaces output only on complete parse success. It describes assets/variants; actual OBJ/GPU loading remains owned by the renderer/asset layer.
