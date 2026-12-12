# ArmorMetaLoader (custom armor.meta)
The dedicated ArmorMetaLoader parses the existing FX3 custom syntax (not generic XML):
- <armor> containing multiple <obj %xmlname="...",%xmlid=N> entries
- <cfg.%count=N,pos1={x,y,z},...>
- path/path2/... and lvl/plcfg flags

It resolves each declared model path as authored. The host engine supplies LoadModel and AttachModel callbacks because the gameplay library does not own renderer/GPU resources or a Player skeletal/scene implementation. LoadModel should resolve $root, parse OBJ/MTL and create/cache a renderable mesh handle. AttachModel attaches that handle to the player's armor visual component at the given local offset. Detach callback removes visual attachments; cache lifetime is host-controlled.

Transactional parse: output is only replaced after all entries validate. Equip loads/attaches each part sequentially; host should detach already-attached parts on callback failure if it requires atomic visual equip.
