# Ragdolls of a game

This page tells how a ragdoll of [a `.game` file](game_format.md) moves. [Objects of a game](game_objects.md) has its keys, and
[Physics and ragdolls](../game/physics.md) has examples.

## The points

A ragdoll is a set of points, as [the skeleton format](skeleton_format.md) gives them. A point is at the origin of each bone of the live
limbs, and one more is at the far end of each last bone. That is the end of the stroke that goes furthest out with
its pen. Thus the end of a head is its skull, and not a thin line on it. The
body is what the setup pose draws, and another attachment of a `slot` changes the drawing alone. A link holds each point at its length from its parent.

## The step

In each step, after the blends, the pose of the sprite gives the place of each point in the room. A blend after a change
of the sprite moves the places from the pose where it starts, as it moves the drawn limbs. The step then has 4 substeps,
as extended position based dynamics with small steps solves a body. In each substep each point moves by its speed and
its gravity, and the gravity across is the wind. A drive pulls the root toward its place in the pose, which moves
through the step. Thus the ragdoll follows the instance with no lag.

Each other point has a drive at its joint. The drive turns the bone of the pose by the turn of the reference bone above
it in the ragdoll. It then pulls the point toward the end of that bone. A joint on the root takes the upright line of
the body as its reference bone. Thus a hit bends the joints that it lands on, and the rest of the body keeps its shape.

Then each joint stays inside its limits, the links hold, and the solid tiles and the floor of the room stop the points.
Last, the links hold again after the stops. Thus a foot that holds to the floor does not pull its leg apart. A root with
a strong drive is heavy, and the links move it little. The turn of a joint moves the points above it by the part that
the strength leaves. Thus a strong body leads its limbs, and a limp body swings with them.

## The drives

A drive is a spring with a damper, as the physics constraint of Spine has. The `strength` is the part of the gap to the
pose that the spring closes in one step. A `strength` of 1 holds the pose rigidly. The `damping` is a part of the
critical damping. At a `damping` of 1 a limb comes to its pose and stops with no swing past it. A lower `damping` lets
it swing past the pose and back.

The joints on the root have the whole strength. So do the points on the line of the body from the root up to the head.
Each other joint keeps the `falloff` of the strength of the joint above it. Thus the body holds its pose and its head
up, and the hands and the feet hang loose.

The drives hold the body up against the gravity. A point takes the part of the gravity that the strength of its joint
does not hold. The mass of a point does not change the swing of its drive. Thus a heavy body and a light body follow the
pose at the same speed. The gravity and a hit move them by their masses.

A [loose bone](skeleton_format.md) of the skeleton has no mass, and it swings from the body at each strength.

## The limits and the turns

The limits of a joint are the least and the most angle of its bone from its reference bone over the frames of the
skeleton. Each limit lets the bone go the `slack` past it. A bone that bends past a limit turns back onto it, and the
body turns the other way by its mass. Thus a knee does not bend the wrong way, and a head does not swing round its neck. A joint whose range is a whole
turn has no limit. A sprite with a scale of -1 on one axis has its limits mirrored.

An instance that turns, as the sign of its `image_xscale` or its `image_yscale` changes, mirrors its ragdoll at that
step. The points, their places in the pose and the planted feet mirror about the place of the instance before the step.
Each point keeps its speed, and the spin turns the other way. Thus the body turns at once, as its sprite turns, and the
limbs do not swing across it. A limp ragdoll does not turn.

## Contacts

A point that a tile or the floor stops is in a contact. The press of the contact is the speed that the stop takes from
the point. A point that moves along the contact less than the `static_friction` of the press stays still. Else the
`dynamic_friction` of the press comes off its speed along the contact. Thus a hard hit slows a slide more than a light
one.

A point that hits a contact faster than twice its gravity in a substep comes back at the `restitution` of its speed. A
contact takes energy from the body and gives it none. Thus a foot plants, slides a little, and a body that falls bounces
little and comes to rest.

The two frictions take the part that the `strength` leaves. A strong body moves its feet as a step does, and friction does
not hold a foot away from its pose.

A limp body has the thickness that its skeleton draws. A contact keeps each point off the tile by half the stroke of its
limb, and a head by its radius. A point that is nearer as the body goes limp stays there, and thus it does not jump. A
body with a strength stands on the points of its pose.

## A limp body

At a strength of 0 the ragdoll falls limp, as a fighter falls when a hit lands on it. At that step the body takes the
speed and the spin of the instance, and the limbs keep their own motion. The body then flies with the whole gravity, and
no drive pulls the root. The joints of a limp body give it no speed and no spin.

A joint below the joints on the root keeps the `tone`. At 1/64 it is less than the weight of a limb. Thus the body folds
where it lands, inside its limits. A higher `tone` springs the limbs toward the pose of the sprite, and a low `damping`
lets them swing past it. Thus a body can fold about a hit and open again in the air. A rule can set the `tone` to 0 as the
body lands, and the body then crumples.

While the body is limp, the instance moves across under the root. At the step its strength
comes back, the instance moves across to the root, and the pose rises from there.

The live limbs draw from the points of the ragdoll, each bone turned from the pose to its bone in the ragdoll. Each
instance of an object with `ragdoll` has its own ragdoll, whatever their count is.

## Mass and impulses

Each instance is a body, as a fixture of GameMaker is. Its mass comes from its `density`. Each bone of a ragdoll is a
rod with the mass of its length at that density. Each end of the bone takes half of the mass. An instance with no
ragdoll has the mass of the area of its mask.

A spring and a link share their pull between their points by the masses. Thus a light hand moves more than the heavy
body that it hangs from.

The body also has a moment of inertia about the center of its mass. Each rod adds its own inertia, and the parallel
axis adds its mass times the square of the way to the center. In each step the inertia comes from the pose. The spin
then changes as the inertia changes, and the angular momentum stays. Thus a tuck turns faster.

An impulse adds the impulse over the mass to the speed. It acts at the place of `other`, or at the center where the
event has no `other`. Its turn about the center, over the inertia, adds to the spin. The speed across turns to the
side that `other` faces, else to the side that `self` faces. The impulse then turns by the `image_angle` of that
instance.

Points of a ragdoll inside 12 pixels of the place take the speed once more, and the body bends there. Thus the same
impulse moves a heavy body less, and a hit high on the body turns it.

The spin turns the body, and the pose of a ragdoll turns about its center. A body on the floor has no spin, and a
body that stands springs back upright by its `strength`. At the step that a ragdoll falls limp, each point takes the
speed and the spin of the body. The angle of a limp body is the lean of the line from its root to its head, from -180 to
180 degrees. Thus a rule can choose the way up from the back or from the front. At the step that it rises, the body is
upright with no spin.

## Reaches and feet

Each `ik` of the skeleton is a reach of its limb, as [the skeleton format](skeleton_format.md) gives it. In each step, before the springs,
the reach turns the pose of the limb toward a place. The end goes to the place, and the joint keeps the length of each
bone. A place that `skeleton_bone_state_set` gives holds for one step. A relative place goes from the place of `self`,
and it takes the scales of `self` and then its turn. The reach takes the whole mix, and the mix of the `ik` holds for
the bake alone.

A foot stays where it lands. The end of a reach is on the floor where a solid tile stopped the bottom of the
instance, and the strength is above 0. The pose must also put the end at most 2 pixels above the bottom of the mask, or
below it. The foot then stays at that place while its pose stays inside 2 pixels of it across. Past that, the foot
slides with its pose and stays 2 pixels from it.

A planted foot lies on the bottom of the mask. Thus its drive does not
press it into the floor, and its friction comes from its weight alone.
