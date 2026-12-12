# Central nervous system and named peripheral nerve gameplay model

Added `XWeNeuralNetwork` as a deterministic gameplay abstraction.

- CNS regions: brain, brainstem, cervical, thoracic, lumbar and sacral cord.
- Named peripheral pathways: bilateral brachial plexus, radial/median/ulnar,
  femoral/sciatic/tibial/common fibular; vagus is represented for autonomic hooks.
- Injury lowers integrity/conduction and can block motor/sensory availability.
- Route integrity is mapped to relevant skeleton regions; `ApplyTo(human)`
  transfers it into tissue/neural status so `MotorOutput` gates muscle torque.
- Autonomic function placeholders track heart rate, breathing, digestion, bladder
  and sweating drive; brainstem injury can impair them.

This is a gameplay abstraction, not clinical neuroanatomy: pathways are grouped
rather than a full branching nerve graph, and no neuron/synapse/brain simulation
or medically calibrated injury model is implied. Sensory is currently queried as
availability, not rendered as tactile/proprioceptive input to AI/player.
