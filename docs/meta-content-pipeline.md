# XWe metadata content pipeline

Gameplay MetaCatalog loads .meta files recursively from a supplied directory. The format is compact INI-like key/value text (not XML): mandatory [meta], kind and id; supported kinds are armor, ammo and weapon. Blank lines and lines beginning # or ; are ignored. Duplicate kind/id keys fail the load. Parsing is transactional; on failure the prior catalog stays intact.

Armor example:

    [meta]
    kind=armor
    id=kevlar_vest_q3
    slot=torso
    material=composite
    quality=3
    durability=120
    protection=0.34
    mobilityPenalty=0.12
    weightKg=3.8
    priceMultiplier=1.0

Armor slots: head, torso, arms, legs. Materials: fabric, ceramic, composite, steel, titanium. Quality is 1–6; the BodyArmor quality tier scales config fields at construction.

Ammo example:

    [meta]
    kind=ammo
    id=556_standard
    quality=2
    damageMultiplier=1.0
    penetrationMultiplier=1.0
    velocityMultiplier=1.0
    priceMultiplier=1.0

Weapon example:

    [meta]
    kind=weapon
    id=rifle_556
    magazineCapacity=30
    initialReserve=120
    secondsPerShot=0.095
    reloadSeconds=2.0

C++ use: instantiate MetaCatalog, call LoadDirectory("assets/meta", &error), Find("armor", "kevlar_vest_q3"), then CreateArmor(record, config, &error). Corresponding CreateAmmo and CreateWeapon methods convert the typed records.

Sample definitions live under assets/meta/armor, assets/meta/ammo and assets/meta/weapons. This iteration provides parsing, lookup and typed conversion only; it does not instantiate runtime entities, hot-reload or parse XML.