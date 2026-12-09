# XWe XML .meta content pipeline

MetaCatalog recursively loads custom XML .meta files from a directory. The root element is meta and its required attributes are kind and id. Supported kinds are armor, ammo and weapon. Child elements contain scalar fields; blank lines are irrelevant, XML comments are skipped. Duplicate kind/id entries fail the whole load transaction and the prior catalog remains intact. The parser intentionally supports this constrained XML shape (root attributes plus simple text child elements), not arbitrary nested XML, namespaces or entity-rich documents.

Armor example:

    <?xml version="1.0" encoding="UTF-8"?>
    <meta kind="armor" id="kevlar_vest_q3">
      <slot>torso</slot>
      <material>composite</material>
      <quality>3</quality>
      <durability>120</durability>
      <protection>0.34</protection>
      <mobilityPenalty>0.12</mobilityPenalty>
      <weightKg>3.8</weightKg>
      <priceMultiplier>1.0</priceMultiplier>
    </meta>

Slots: head, torso, arms, legs. Materials: fabric, ceramic, composite, steel, titanium. Armor quality is tier 1–6 and its BodyArmor tier profile is applied by the armor object at construction.

Ammo example:

    <meta kind="ammo" id="556_standard">
      <quality>2</quality>
      <damageMultiplier>1.0</damageMultiplier>
      <penetrationMultiplier>1.0</penetrationMultiplier>
      <velocityMultiplier>1.0</velocityMultiplier>
      <priceMultiplier>1.0</priceMultiplier>
    </meta>

Weapon example:

    <meta kind="weapon" id="rifle_556">
      <magazineCapacity>30</magazineCapacity>
      <initialReserve>120</initialReserve>
      <secondsPerShot>0.095</secondsPerShot>
      <reloadSeconds>2.0</reloadSeconds>
    </meta>

C++ usage: construct MetaCatalog; call LoadDirectory("assets/meta", &error); Find("armor", "kevlar_vest_q3"); then CreateArmor(record, config, &error). CreateAmmo and CreateWeapon provide corresponding typed conversions. Runtime object construction, hot reload, and engine-wide asset registry integration remain caller-owned/not implemented in this pass.

Sample files are located in assets/meta/armor, assets/meta/ammo and assets/meta/weapons.