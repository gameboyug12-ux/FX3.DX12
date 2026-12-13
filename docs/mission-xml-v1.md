# FX3 Multi-Mission XML Package v1

Extension: `.fx3missions.xml` (UTF-8). One package contains one or more ordered missions.
This is a portable authoring/interchange format. It can declare references to compiled XWS .xwb artifacts, but the current engine/editor does not load or execute those bytecode artifacts.

## Structure

```xml
<?xml version="1.0" encoding="UTF-8"?>
<FX3MissionPackage version="1" packageId="campaign.demo" name="Demo Campaign">
  <Scripts>
    <Script id="script.intro.start" language="XWS" compiled="true" artifact="scripts/intro_start.xwb" entryPoint="OnMissionStart"/>
  </Scripts>
  <Missions>
    <Mission id="mission.intro" name="First Contact" order="0" type="story">
      <Description>Short mission synopsis.</Description>
      <ScriptRefs>
        <ScriptRef scriptId="script.intro.start" event="OnMissionStart"/>
      </ScriptRefs>
      <Briefing>Player-facing briefing text.</Briefing>
      <Dependencies>
        <!-- Optional: <Dependency missionId="mission.previous"/> -->
      </Dependencies>
      <Objectives>
        <Objective id="obj.reach" type="reach" order="0" required="true">
          <Title>Reach the checkpoint</Title>
          <Description>Move to the marked location.</Description>
          <Target id="checkpoint.alpha"/>
          <Parameters>
            <Parameter name="radius" value="5.0"/>
          </Parameters>
        </Objective>
      </Objectives>
      <Rewards>
        <Reward type="credits" amount="250"/>
      </Rewards>
      <Metadata>
        <Tag>tutorial</Tag>
      </Metadata>
    </Mission>
  </Missions>
</FX3MissionPackage>
```

## Rules

- Root must be `FX3MissionPackage`, `version="1"`; `packageId` and `name` are recommended.
- `Mission` IDs are non-empty and unique package-wide; names are required.
- Each mission must have at least one `Objective`; objective IDs are non-empty and unique within that mission.
- Objective `type` is required. `order`, `required`, `Target`, `Parameters`, dependencies and rewards are optional.
- Optional package-level `<Scripts>` contains compiled script declarations: unique `id`, `language="XWS"`, `compiled="true"`, and an `artifact` path ending in `.xwb`; `entryPoint` is an optional symbolic entrypoint.
- A mission may contain `<ScriptRefs>` with `scriptId` and `event`; references must resolve to a declared script. These are binding metadata only; no runtime dispatcher is currently implemented.
- Dependencies must reference existing mission IDs and should form a DAG (no cycles). The editor's current basic validator checks root/version, mission IDs/names, and objective IDs/types; it does not yet verify dependency graph semantics.
- XML text is escaped normally (`&amp;`, `&lt;`, `&gt;`). Treat external XML as untrusted; do not enable DTD/entity expansion.
- Unknown elements/attributes should be preserved by future full editor implementations; current validator only checks the required structural subset and does not rewrite files.

## Status

Implemented: documented v1 structure and editor-side structural validation for packages.
Not implemented: mission authoring UI, XSD enforcement, dependency-cycle analysis, .xwb bytecode loader/verifier, XWS compiler integration, event dispatcher, entrypoint resolution, gameplay validation, or engine integration. .xwb is treated as an opaque compiled artifact.
