# Human neural injury and ragdoll bridge

The gameplay layer now exposes a stylized 31-node anatomical hierarchy, tissue classes
(skin, muscle, tendon, ligament, bone, organ, nerve), muscle activation/fatigue and
joint motor outputs. The nerve-path records are semantic motor/sensory routes from
spinal regions to body segments; they are not a validated anatomical connectome.

## Motor-control loss

Use `ApplyTrauma(segment, TissueKind::Nerve, joules, penetration)` to damage a
segment's nerve tissue. Severe damage reduces conduction and sets a blocked/severed
status. `MotorControlAvailable(segment)` reports whether voluntary motor output
can pass. Joint `MotorOutput` is suppressed if either side of that joint has lost
motor control, so e.g. a severe peripheral nerve injury to the left thigh disables
the knee's muscle drive in this model. Sensory status is recorded separately in
`NeuralStatus`, but sensory perception is not yet simulated as gameplay feedback.

## Runtime adapter

`XWeHumanRagdollAdapter::Step(human, ragdoll, dt)` advances biomechanics, maps
available muscle motor torques onto the coarse 13-body ragdoll, then steps physics.
This is a coarse semantic mapping: several anatomical joints share torso/head bodies,
and hands, fingers, clavicles, patellae, and individual vertebrae are not independent
rigid bodies in the current ragdoll backend.

## Accuracy boundary

This is game-oriented procedural anatomy, not full medical anatomy or realistic nerve
simulation. Nerve routes, conduction, trauma thresholds, healing, and muscle recruitment
are approximations; there is no detailed brain, spinal cord segment model, branching
peripheral nerve graph, synaptic simulation, or validated biomechanics. Those would
require a much larger data-driven anatomy and calibrated solver.
