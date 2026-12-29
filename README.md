# Visualization engine dx11

A project to explore some things, based on https://github.com/Pindrought/DirectX-11-Engine-VS2017

## Workspaces

The window title bar contains the workspace tabs. Drag the empty area
to move or snap the window and double-click it to maximize or restore.
The application icon is the isometric reduced-word tree of the free group
on three generators. Run `python source/window/cayley_icon.py` with Pillow
installed to rebuild its multi-resolution Windows resource.

Dark theme is the default. Change it in **Main menu** for all tabs.
Open a mode from **Main menu**. Click **+** or press Ctrl+N to return to the
launcher, drag tabs to reorder them and use Ctrl+W to close the active tab.
The drop-down at the left of the strip lists all tabs. 3D simulations pause
offscreen. SEM workers continue, with one job at a time across the process.
Reopening a live session from the launcher focuses its owner. Choose a new
session on CSV3D import for an independent pipeline.

## Solar system

Open **Solar system** for the current UTC instant. **Set UTC** accepts a date
and pauses the simulation. The speed selector runs forward or backward.
**Now** returns to the computer clock. Each tab has its own time and camera.

- **Orthographic** switches from the default perspective to parallel projection
  while preserving scale at the focus plane. Surface flights transition to
  perspective and restore the selected projection on return.
- **System** looks from ecliptic north toward the Sun. The heliocentric
  J2000 ecliptic frame has +X toward the vernal equinox (screen right)
  and +Z north. Use right drag to rotate, middle drag to pan and the wheel to zoom around the cursor. The scale bar applies
  at the depth of the focused body. Middle drag uses the shared camera
  with a pixel scale fixed at the grabbed surface or focus plane. Double-click a marker or type part
  of a name in the body selector to focus a planet or moon.
- **Earth** shows the illuminated hemisphere. **Site** tracks the entered
  geographic location and displays the local axes. Right drag to disengage.
  In **Earth observer** use signed decimal degrees, positive north/east.
  The initial site is 55 degrees 45 minutes N, 37 degrees 37 minutes E.
  The Earth axis, orbit, reference planes and local frame stay visible.
  **UTC offset (h)** defaults to +3 and accepts fractional hours. It changes
  the dial's civil date and time without changing the simulation instant.
  The dial marks where the chosen meridian crosses the parallel at each
  local hour. Silver denotes midnight and gold denotes noon. The violet
  sphere shows the site and its local HH:MM. At the poles
  the parallel collapses to a point.
  In every view local X points east along the latitude circle, Z points
  along Earth's rotation axis toward Earth N, and Y is Z cross X. The
  local XY plane is parallel to the equatorial plane. The ecliptic and
  equatorial overlays pass through Earth's centre.
- **Fly to surface** puts the eye 1.8 m above the reference ellipsoid
  looking along local +Y with +Z up. This direction points below the
  horizon away from the poles. The ground becomes translucent near
  landing to show the axes and sky through it. Camera input stays locked
  during flight and on the ground. **Return to ecliptic north** fits
  Earth's orbit with a margin.
- On the time bar, **Enlarge** hides other bodies,
  exaggerates the three radii and multiplies the Moon's geocentric distance
  by 55 for readability. The independent **Earth radius vector** draws the heliocentric
  angle in the ecliptic XY plane, increasing counterclockwise from +X.
  Flight from this view restores physical sizes on approach and the
  enlarged view on return. The ecliptic triad stays above the scale bar
  at lower left and also appears centrally during flight and on the ground.
- **Layers** controls point markers, labels, additional orbits, small
  satellite markers and the focused pole. Distances and body radii use
  the same kilometre scale. Labels and guides are screen annotations.
  Small satellites without a published radius in the included table
  are represented by optional markers only.

### Solar data and accuracy

All runtime data is local. Keep the **Data/Solar** folder next to the EXE.

- [Astronomy Engine](https://github.com/cosinekitty/astronomy) by Don Cross
  (MIT, vendored C source) provides planetary, lunar and Galilean positions,
  planetary poles and spin, Earth orientation and observer coordinates.
  UTC approximates UT1. Positions are geometric, without light-time,
  atmospheric refraction or terrain.
- [JPL satellite elements](https://ssd.jpl.nasa.gov/sats/elem/) and
  [physical parameters](https://ssd.jpl.nasa.gov/sats/phys_par/) supply
  456 moon records excluding Pluto. Other than the Moon and the four
  Galilean moons, positions are illustrative two-body estimates from
  fixed mean elements. Their phase can drift substantially. For these
  satellites the orbital pole is used as a spin-axis approximation.
  Use [Horizons](https://ssd.jpl.nasa.gov/horizons/) for precise ephemerides.
- [D3-Celestial stars.6](https://github.com/ofrohn/d3-celestial/tree/master/data)
  supplies 5,044 fixed J2000 star positions, magnitudes and colour indices.
  Earth uses the [three.js Earth texture](https://github.com/mrdoob/three.js/blob/dev/examples/textures/planets/earth_atmos_2048.jpg).
  Attributions are in Data/Solar. Planet shading, Saturn's rings and
  the sky gradient are illustrative.

## Math sandbox

Each tab starts with the quotient map C6 -> C3. Choose **Four views** for
Diagram, Map ribbons, Cayley graph and Cayley table together. Each pane
has a view selector. Drag the divider, zoom with the wheel, pan with the
middle button and reset with **Fit**.

- Diagram supports directional selection boxes, multiple selection, alignment
  guides, axis constraints and adjustable fixed arrow lengths. The map editor
  opens from the diagram when creating a map. Adding a map preserves every pane's
  view mode. The selection menu offers composition for two consecutive arrows.
  **Edit morphism** in the left sidebar updates the selected arrow in place and recalculates dependent
  compositions. **Edit factors** opens the constituent arrows of a composite.
  In Ribbons, double-click a generator and drag to its new image, or click
  the target next. The selected arrow takes precedence for parallel maps.
  Invalid images leave the existing map unchanged.
- The Diagram creation menu groups constructors by category and places
  new objects at the chosen point. The group families include
  cyclic and dihedral groups, products, S2 through S4, A3 and A4, the quaternion
  group Q8, the Klein four-group, free groups and free abelian groups.
  Free groups have 1–12 generators. Lowercase letters denote generators and
  uppercase letters their inverses. Free modules and free abelian groups also
  support a countable basis.
- In Cayley graph and Map ribbons a free group has five levels of reduced
  words. Up to three generators share a chart. The selected word in a chart
  is the prefix of words in the next chart. A free source has one ribbon per
  generator. Direct images receive the image color, while other elements in
  the generated subgroup receive a half tint. Finite groups use subgroup
  closure, integer rows display coordinate projections and free targets use
  folded labelled graphs to test membership.
- Sets, residue rings, prime fields and cyclic modules support concrete finite
  calculations. A scalar ring Z/r acts on Cn when n divides r. The product of
  two copies can act via either projection. Subgroups, ideals, submodules and
  subsets appear as children with inclusion maps. Number bases are Z, Q, R and
  C, plus N for sets. The polynomial calculator accepts integer coefficients up
  to degree three. Integer subgroups and ideals are specified by a generator.
- The construction tree displays TeX names, definitions and types. Names are
  editable. Functions on finite sets have a value for each input, including
  when their target is an integer lattice. Homomorphisms have generator images
  with relation checks for finite groups and tests for unit preservation and
  scalar actions where applicable. Other rules can be recorded in LaTeX and
  are explicitly marked unchecked.
- Map ribbons displays integer axes as independently scrollable rows with
  fading ends. While the pointer is over a row its scroll takes precedence
  over zoom and the row returns to its origin when the pointer leaves.
  A countable basis scrolls vertically as a unit. Gold marks the kernel
  and mint the image of finite group maps. Diagram labels minority map types
  or all types in a tie.
- For real functions the map editor accepts expressions in x, such as
  `sin(3x)`, `exp(-x^2)`, `|x|`, `log(x,2)` and `if(x<0,-x,x^2)`.
  Operators include +, -, *, /, %, powers and comparisons. The parser
  supports pi, e, trigonometric and inverse trigonometric functions, logs,
  roots, abs, min, max and rounding. Undefined values leave gaps.
  **Range** sets the intervals on both number lines. Hovering over the source
  traces an image. Hovering over the target traces the numerical preimage
  inside the displayed source interval I. Sampling may miss very narrow
  branches, rapid oscillations and isolated points. Finite maps use their
  exact element tables.
- Map ribbons and Diagram use the same objects and arrows. Use Shift+A
  over either canvas to create an object. Click empty space to deselect.
  The mouse wheel zooms about the pointer outside scrollable strips and plots.
  **Whole diagram** starts with Diagram coordinates, including isolated objects.
  Drag a ribbon heading to reposition just that view. **From Diagram** copies
  the current Diagram positions into the ribbon view. Saved scenes retain each
  whole view’s layout. A bar marks the source and a triangle marks the target
  on the ribbon itself. Hovering over
  a displayed element traces images and preimages separately. Paths through
  two or more arrows and explicit composites have half the highlight intensity.
  Real lines in this overview use samples. Integer rows and countable bases
  also scroll in the overview. Each module row shows one coordinate.
  A multi-selection restricts the overview to its objects and arrows. **Chain**
  groups connected inclusions. The Closed interval constructor supports a
  nested family, and a single interval can be extended with subintervals.
  A subgroup offers its left coset set with the canonical projection.
- Category objects have no element cells. The arrows between each ordered pair
  appear together in a Hom set. Select two abstract category objects to construct
  a coproduct. Set coproducts appear as tagged disjoint unions.
- **Curry action** creates the representation of a group action in the symmetric
  group of its set. For finite examples, editing the permutation representation
  also updates the original action table.
- Hover over a legend entry to emphasize one right action in Cayley graph.
  Click a table entry to choose operands. Residue rings also offer Multiply.
- Open Proof in the regular workspace to edit a statement, reasons and
  LaTeX formulas. Use dollar delimiters in prose and plain TeX in the
  formula field. Object and arrow buttons insert notation and associate the
  current step with a diagram selection. The Formula steps option follows this draft.
  Live preview supports a subset of TeX. Copy LaTeX exports the source as an
  amsthm proof. Drafts are held in memory until the tab is closed.
- Abstract objects and formal arrows support free category diagrams.
  Deleting an object also removes incident arrows and dependent compositions.
- Sandbox data lives in the tab until it is closed.

### Maps, sequences and study atlas

- Select an arrow to see its kernel, image and cokernel. Each **+** makes
  an object and its inclusion or projection. A group cokernel uses the
  normal closure of the image. Ring exactness uses the additive groups.
  Diagram can display computed isomorphism types or formal kernel and cokernel
  labels. For maps between finite-rank integer lattices the types are computed
  by Smith normal form. Unsupported calculations retain formal labels.
- **Build short exact sequence** constructs 0 → ker f → G → G/ker f → 0.
  In **Diagram**, right-click an arrow to toggle **Show kernel** and
  **Show cokernel** independently. Both are nested under the original arrow
  in the construction tree. A presentation projection displays its kernel
  as the normal closure of the relators. Right-click a node to inspect
  exactness or use **Show full definition** to see its structure.
  The snake lemma includes both rows of kernels and cokernels.
  Use **Chains** for sequence checks. **Start chain here** and **Append map** let you assemble a chain
  one arrow at a time. Scroll the checks for witnesses, homology quotients
  and sections of split short exact sequences. These calculations operate
  on the concrete finite groups available in the editor.
- Each **Diagram** pane has a **Decorated** toggle. A hook denotes a
  monomorphism, two arrowheads an epimorphism and a wave an isomorphism.
  Finite group maps are classified from their images. Right-click a
  symbolic arrow to set **Property**. In a general category mono and epi
  together do not imply iso. Where kernels and cokernels are defined,
  a mono has zero kernel and an epi has zero cokernel. Symbolic diagrams
  take these structures as assumptions.
- In **Diagram** choose a node or arrow and edit its TeX label. The inline
  renderer uses KaTeX fonts and a subset of TeX including scripts, Greek
  letters and blackboard bold. **Copy tikz-cd** exports a sequence with
  the original labels for a LaTeX document using the tikz-cd package.
- **Study Atlas** opens prebuilt workspaces from Aluffi I–IV, VIII.1–4 and the
  analysis notes. The scene list replaces the construction sidebar.
  **Construction** exposes the current scene's editable objects and maps.
  **My workspace** restores your previous construction. Each scene keeps
  its own edits, selection, layout and step until the tab is closed.
  Diagram and Ribbons viewing preferences carry over across scenes.
- Each new atlas workspace starts with **Map ribbons** above **Diagram**
  on the left and **Proof** (Text) above **Animation** on the right.
  Proof also offers **Formula steps** and **Lean 4**. The four panes share
  the current step. Selecting an arrow in Diagram changes the displayed map
  in Map ribbons. Abstract constructions
  use representative elements and ellipses. **Try example** opens a concrete
  illustration where available. Diagrams contain the maps, inclusions and exact sequences.
  **Lean 4** switches a Proof pane to the source corresponding to that card.
  In a regular workspace the same switch opens a separate editable Lean draft.
- **Animation** previews the selected step. **Play** runs the proof from
  that step. Click the picture to pause or continue, drag the timeline to
  seek, or use **Restart**, **Loop** and the speed control. Each step lasts
  five seconds at 1x. Multiple animation panes share one playback clock.
  In a standalone scene the same pane follows the Proof notebook.
- The 60 selected theorem exercises from Paolo Aluffi, *Algebra: Chapter 0*,
  follow their respective sections in book order. Search the chapter by
  title or exercise number, for example II.4.16. Each has a Russian proof,
  a definition, LaTeX steps and a schematic editable diagram. These entries
  have no separate Lean formalization or finite example. The moving formulas
  and paths illustrate the argument. They do not certify its validity.
  To regenerate the exercise masks, run `python Data/Math/typeset.py --exercises-only`.
  ExerciseModels.tsv lists node kinds (s, g, r, m, c), one-based pairs of
  endpoints with labels, and one group of highlighted arrow indices per step.
- On migrated cards, a proof step selects a **set of actual arrows** in both
  views. Compare the upper/lower rows in **I.3.2**, or try **II.10.1 → Try
  example**: both bracketings of multiplication are tested on all 216 triples
  of the noncommutative group D₃. Change a table value to see whether the two
  paths still agree. A match is exact **for that finite model**, not a proof of
  the theorem. Other statuses distinguish a numerical example, a schematic
  general case, an unverified binding, and a checked mismatch. The explanation
  describes the authored construction, not a proof about a user's edits.
- Ribbons show independent scrollable windows on the infinite number
  carriers ℕ, ℤ, ℚ, ℝ and ℂ, including **Whole diagram**. Wheel over a
  strip moves its window; ℕ stops at zero. ℚ/ℝ/ℂ are sampled windows, not
  finite enumerations. Ctrl+wheel changes the grid on ℚ/ℝ or the imaginary
  slice on ℂ. Existing free-module coordinate controls still work.
- Free-group Ribbons use reduced-word Cayley charts in all scopes (single,
  Whole diagram, inclusion chains and multiselection). For finite rank
  greater than three and natural/integer/rational countable bases, the generator ports form
  one continuous, horizontally scrollable basis ribbon. Each block of one
  to three generators has its own Cayley chart rooted at identity; chart
  centers, generator extensions and basis cells move together from their
  actual global indices. At either viewport edge the chart and its
  extensions fade into the closed silhouette of its 3D projection. A
  countable continuation has an ellipsis; a finite basis stops at its
  endpoint, without an invented continuation. Integer and rational bases can use
  explicitly enumerated basis indices, not a finite truncation of the set. The actual N or finite carrier
  object, when visible, uses the same scroll position as its free-group
  chart in that view. Hovering a visible reduced word traces evaluated
  images and visible preimages, not an enumeration of infinite fibers.
  A directly created countably generated group has its own initially
  hidden natural-number basis.
- Free groups and manually created free modules have a generating-set
  object and canonical inclusion. Show/hide that automatically created
  basis using the free object's right-click menu. Right-click any
  noncategorical carrier to generate its free group; finite carriers up
  to 26 elements support the reduced-word editor, while larger or abstract
  carriers retain a symbolic family of generators without fake enumeration.
- In the Diagram, click a node for a node-only selection; dragging an
  existing multiselection moves the group. Ctrl+A selects visible nodes
  and arrows, Delete removes the selection, Escape cancels/clears. Ctrl+Z
  and Ctrl+Y (or Ctrl+Shift+Z) undo/redo document edits, including moves,
  generation, map edits and deletion, separately for each cached document.
  Up to 24 graph-edit snapshots are kept in memory per document; this
  does not add full-document disk persistence or clipboard paste.
- The top toolbar **Help** opens a separate controls window. Rename
  nodes and arrows from their right-click menus; labels are editable LaTeX.
- **Probes** keeps up to six independently colored semantic elements in a
  document. Alt+click an element in a ribbon, plot, finite table or Cayley
  view, or enter its value in the Probes panel. Alt+click empty space in
  Diagram or Ribbons to clear all probes and keep the current selection.
  Pinned images and preimages follow maps and compositions in every view.
  Changing a map recomputes the traces. Forward and inverse searches remain
  separate, so unrelated siblings of a forward image are not selected.
  Infinite numerical and reduced-word inverse searches are explicitly
  bounded samples, not exhaustive proofs. Pins are included in scene JSON.
- **Analysis** binds a dynamic investigation to a supported computable map:
  epsilon–delta, a sequence tail, secant/tangent candidates, signed Riemann
  sums or finite open covers. Choose the actual map or **Add example map**,
  then **Show linked plot**. Changing parameters immediately updates the
  shared plot annotations, bands and diagram map summary. Function checks
  are numerical; finite interval coverage uses exact strict endpoint tests.
  Investigation parameters are part of the editable document and history.
- **Mathematical properties** in the left sidebar follows the selected object or map, with exact finite
  checks, properties derived by construction, numerical checks, assumptions,
  counterexamples, and unchecked rows distinguished explicitly. Changed
  defining arrows rebuild supported exact constructions in place; when a
  rebuild would be unsafe, prior objects and links remain as visibly marked
  detached snapshots.
- Unbounded real line ribbons have soft fading ends with no fake endpoint
  or directional arrow. Scroll an actual real ribbon to pan its visible
  window; the isolated source and target can be panned independently.
  Three-dimensional free-group charts place the two positive tilted-axis
  generators on their lower branches, retaining the positive vertical unit.
- **Scenes** saves/loads named, editable mathematical scenes as versioned
  JSON files under the user's local application data
  `DX11VisualizationEngine/Scenes`. Saving includes object/arrow IDs,
  finite tables, abstract types, rules, formulas and compositions,
  hidden bases and derived structures, names, proof draft and its links,
  view settings and extra panels. Save an atlas example as a free-standing
  editable mathematical document: its authored parameter panel is not
  serialized, but the resulting graph and proof are.
  A saved name is replaced only after selecting the overwrite checkbox.
  Load validates the entire file before changing the workspace; the previous
  workspace can also be restored from Scenes after a successful load.
  The scene format is bounded and rejects unknown versions, malformed data,
  missing references, invalid finite operations, and inconsistent composites.
- Eleven ready-made Scenes cover a finite quotient and representative
  independence, polynomial evaluation through a ring map, a split exact
  module sequence, infinite sequences and real functions, finite and
  symbolic free groups with a free module/basis, and spatial graphs and projections.
  Five larger workspaces combine three cyclic product factors with universal
  maps and pinned elements; free and direct products with a dihedral
  presentation and its normal closure; a finite functor, pullback and
  compatible cone; tensor, symmetric and exterior powers with determinant
  factorization; and a sequence, curve, surface, graph object and Riemann lab.
  These five open with Diagram on the left and Whole diagram in Map ribbons
  on the right, with their prepared probes. Saved scenes keep their own layout.
- Numeric sets can have one to 26 coordinates. Choose a Function between
  numeric products and enter one computable expression per real output in
  `x1`, `x2`, and so on. In Plot or Hybrid, use the **3D** toggle for eligible
  graphs. **Plot range** selects three distinct coordinates of `(x,f(x))`
  and fixes other input coordinates. Right drag rotates the 3D chart,
  middle drag pans independently, and wheel rebuilds the sampled window.
  Discrete or explicitly discontinuous maps display points; real sampled
  curves and surfaces skip detected undefined samples or jumps. A projection
  of a higher-dimensional graph is not an embedding of the whole graph;
  its sampling and inspector checks do not prove global continuity.
- **Table edits** undoes/redoes up to 32 finite map-table edits per document;
  unrelated objects are not rolled back. For migrated finite atlas examples,
  **Save changed tables** writes a versioned per-card overlay under
  `DX11VisualizationEngine/AtlasTables` in the user's local application data.
  Reopen the example and choose **Apply saved tables** to restore it. The loader
  checks the original maps, types and bounds and refuses conflicting edits.
  This is **not a full document save**: added objects, notes, symbolic rules,
  deleted arrows and window/layout changes are not persisted.
- Author semantic scenes in `source/graphics/AtlasSemantics.h` on top of
  `Algebra::Workspace`, independently of ImGui. Both projections use that
  same workspace. `Step` holds arrow references and optional parallel-map
  equality, reevaluated against the edited graph. Old cards without such a
  binding are explicitly unverified; they have not all been semantically
  re-authored. The Lean source is independent of these executable examples.
- From the repository root on Linux, `bash tests/run_atlas.sh` compiles the
  algebra, semantic and headless ImGui tests with a C++20 compiler and the
  bundled assets. No display, DirectX or Lean installation is needed.
  This does not replace a native Windows/DX11 renderer smoke test.
- **Proof** introduces terms before the steps. First appearances open
  automatically. Expand earlier terms for a reminder or open **Словарь**
  to search definitions across all chapters. Chapter search also checks
  the definitions associated with each scene. Definitions.tsv has three
  tab-separated fields per entry. List space-separated scene IDs with
  the introducing scene first, then the term and its explanation. Enclose
  inline TeX in dollar signs and rebuild Formulae.bin after editing.
- **Развёрнуто** in **Proof** or **Formula steps** changes both readers
  in this tab. Choose a formula to select its proof step. Details.tsv
  contains the ID followed by a tab-separated field for each step.
  Each field lists LaTeX lines separated by semicolons and an optional
  plain-text explanation after a hash. Lean source is independent.
- Data/Math/Models.tsv selects a visual model and LaTeX labels per ID.
- Data/Math/Scenes.tsv associates each local ID with a preset and a
  semicolon-separated LaTeX expression per step. Use a single scene ID for
  both directions of an equivalence, with separate steps in the same proof.
  In Atlas.lean the
  Russian metadata uses dollar-delimited inline LaTeX. After editing the
  source regenerate Formulae.bin with **python Data/Math/typeset.py**
  from the project root (pdfLaTeX, pdftoppm and Pillow). The viewer uses
  the bundled masks without requiring a TeX installation.
- Keep Data/Math next to the executable. Atlas.lean contains the source
  and the Russian metadata. Check with **lean Data/Math/Atlas.lean** using
  Lean 4.8.0. No external Lean packages are required. Some entries formalize
  a definition or a key implication under explicit hypotheses. The checker
  verifies exactly the Lean statements. The viewer displays this source
  and does not invoke Lean at runtime.

## Development

Register a mode in `Scenarios()` in `source/graphics/gui/gui.cpp`. Supply a
Scene loader for the shared 3D editor or a factory accepting an ID3D11Device pointer and returning a fresh Panel
for a custom UI. The shell owns the tab lifetime. Keep mutable state on
the instance. The 3D editor also uses this registry for its demo selector.

Build the x64 solution with MSBuild. Override PlatformToolset with v145
on Visual Studio 2026 if v143 is unavailable. Run these standalone checks
in an x64 Developer Command Prompt from the repository root.

```bat
cl /std:c++20 /EHsc tests\algebra.cpp /Fo:intermediate\algebra.obj /Fe:intermediate\algebra.exe && intermediate\algebra.exe
cl /std:c++20 /EHsc /utf-8 /DNOMINMAX tests\math_ui.cpp source\graphics\imgui\imgui_stdlib.cpp source\graphics\imgui\imgui.cpp source\graphics\imgui\imgui_draw.cpp source\graphics\imgui\imgui_widgets.cpp source\graphics\imgui\imgui_tables.cpp /Fo:intermediate\ /Fe:intermediate\math_ui.exe && intermediate\math_ui.exe
```


### Finite categories and functors
Open **Categories** in the top toolbar. Create a finite free category from an
editable directed acyclic graph (all identities, all paths and their
composition are generated), or choose a finite relation preset (idempotent or
involution). Free directed cycles are rejected, rather than silently truncated.
Choose a source category and assign each object and generating morphism of a
functor to real objects/maps of the workspace in Set, Grp, unital Ring or
compatible Mod, or to objects and morphisms of a second finite category.
Composition and identity images are derived; relation presets require checked
relations. Arbitrary symbolic workspace rules are explicitly unchecked.
**Example: finite cospan** creates a ready-to-use finite Set functor. **Find
limit/colimit** uses the finite diagram engine, creates the corresponding object
and legs in Diagram, and labels numerical or symbolic evidence. In another
finite target category, all cones/cocones and unique mediators are checked
within a bounded search; the result can be nonexistence or an exhausted
budget, not an invented universal object. Source/target assignments and
category definitions are saved with the scene and participate in Undo/Redo.


### General limits, colimits and graph objects
Select two compatible arrows in Diagram and use the context menu to create a
pullback, pushout, equalizer or coequalizer. These are instances of the same
indexed finite diagram engine: exact finite limits enumerate compatible
tuples; finite Set colimits identify equivalence classes in a tagged union;
supported finite algebraic cases are computed, and larger or unsupported
materializations remain symbolic. Empty finite sets are real carriers.
Compatible families of arrows can generate a unique mediating map, checked
when represented by finite maps. Right-click a typed map to create its graph
object and the two projections and inclusion into the carrier product.
Real-valued graph objects can be rendered as their actual sampled graph.


### Sets, categories and algebra supplements
The Study Atlas groups I and VIII.1 under sets and categories, and VIII.2–4
under tensors, base change and graded algebra. The 26 additional cards each
have editable general diagrams and examples, with finite typed constructions
when the bounded carrier is available and explicit symbolic evidence otherwise.
Use Example inputs to change the tensor rank, prime field, degree or cyclic
orders where offered; Rebuild is undoable. Save the complete edited supplement
through Scenes. The added Tor construction illustrates the cyclic integral
case, not an arbitrary module solver.

Supplementary metadata and definitions are independent of Lean; the original
formalized catalogue and Formulae.bin remain untouched.
`python Data/Math/typeset.py --supplement-only` bakes only missing formula
masks, including authored diagram labels, into FoundationFormulae.bin and
the bounded TensorFormulae cache parts. New cards explicitly state Lean
formalization is absent.

### Chapter IV: Groups, second encounter

The atlas has a separate IV chapter, covering all 22 numbered subsections
with 25 cards: conjugation, the class formula, Cauchy and Sylow theorems,
composition and derived series, symmetric and alternating groups, direct
and semidirect products, and finite abelian groups. Choose **Example inputs**
to select a concrete group case; this creates genuine finite carriers and
maps and is undoable, with saved scenes retaining the selected example.
General statements remain schematic when not formalized. Finite checks do
not establish infinite/general theorems, and unsupported subgroup enumeration
does not present a partial list as complete. The finite-table group engine
supports orders up to 128, including S5 and A5, and explicitly bounds subgroup
enumeration. The IV.6.1 and IV.6.2 examples compute cyclic decomposition and
invariant factors for the represented finite abelian groups.

The original Lean catalogue and prior formula masks are preserved. Run
`python Data/Math/typeset.py --chapter-iv-only` to validate prior caches and
generate just the new Chapter IV masks. The new proof panels state when
Lean has not been formalized.

Map Ribbons stacks the factors of explicit products automatically. Finite
factors are individually projected circular drums, with equally sized
front and shaded rear cells. The back rises at most half a cell height
above the front, regardless of factor size. Upper drums occlude lower
drums where they overlap. Larger factors omit the distant arc with an ellipsis. Infinite
factors instead retain horizontal scrollable rows (real factors are continuous).
Scroll a drum to rotate that factor, or the footer to move within the tuple
window. The front elements determine the current tuple; hovering a component
traces its projections, and Alt+click pins the complete resulting finite tuple.
Symbolic products with known factors do not imply a computed element map.
Free products display tagged alternating reduced words; presentations and
group colimits show representative classes and their relations, with unchecked
word equality clearly distinguished from finite computed carriers. Moving
objects in Diagram preserves their size in Whole diagram. Both canvases use
a subtle square dot grid on a neutral background.

Diagram and Map ribbons share a selection. Shift+click adds an object or
map and Ctrl+click toggles it. Click a map label or band to focus its paths.
While any maps are selected, the remaining bands use one fifth opacity.
In Whole diagram, drag a selection box from left to right to enclose objects
and map labels, or from right to left to include anything the box crosses.
Drag a selected title to move the group within that pane. Double-click a
title and click the destination to define a map. Right-click a title or
map for the same actions as in Diagram.

### Map families and group presentations

- Right-click one or two selected objects and choose **Create Hom object**.
  The menu lists compatible categories and both directions for a pair.
  For one object it also includes End and Aut, plus Inn and Out for groups.
  **Create arrow from member** instantiates a listed function. Out consists
  of cosets, so its elements do not select individual automorphisms.
  Enumeration is bounded. Larger families remain symbolic.
- Select a free group and a function on its basis, then right-click either
  and choose **Extend ... from generators**. Selecting the basis inclusion
  and the function works too. The new arrow evaluates words by substitution.
- **Groups → Group presentation** creates a free group and a quotient.
  **Quotient by relations** starts with an existing free group. For example,
  enter two generators and `a^3, b^2, bab=a^-1` to obtain the six-element
  dihedral group. Uppercase letters also denote inverses. The editor tests
  every relator against the generator images in a finite target.
  Bounded coset enumeration materializes completed tables of order at
  most 128. Otherwise the presentation retains its relations and the order
  stays unknown.
- Atlas II.5.5 and II.7.5–7.7 cover restriction to the basis, presentations,
  descent through the quotient, and the dihedral example. Rebuild the new
  masks with `python Data/Math/typeset.py --presentations-only`.

### Workspace interface

The shared `UiTheme` design system now styles the document strip, launcher,
menu/dropdown fields, buttons, popup/dialog surfaces, property tables and
workspace panels in both graphite and light themes. The document strip uses
an accent indicator rather than saturated tab backgrounds; duplicate document
names keep their explicit IDs. Math sandbox has a quiet command bar with a
separate Atlas step row, responsive catalogue/outline, rounded evidence rows,
segmented proof reading and product/view toggles. All controls retain native
ImGui input and keyboard behavior. Scientific scene and ribbon colors remain
separate from the application chrome. The workspace gallery, chevron combos,
light/dark contrast, theme switching and actual mouse clicks have portable
regression coverage.

### Math workspace architecture

The mathematical sandbox uses one source of semantic truth. It is not necessary
to construct an ImGui window to create or edit an algebraic document.

- **Model:** `MathDocumentModel.h` owns the `Algebra::Workspace`, categories,
  shared selection, derived records, proof bindings, probes and investigation
  parameters. The existing `Group`/ `Arrow` storage and object IDs remain
  compatible with version-1 scene files. Original diagram coordinates remain
  in this legacy storage during migration.
- **Commands:** `MathConstruction.h` provides free objects/bases, presentations,
  products/coproducts, Hom-family creation, and map replacement with affected
  identities. `Algebra::constructionImpact` computes reverse dependencies
  across recorded universal constructions. A changed input invalidates
  dependent certificates transitively without deleting user objects or maps.
  The old carrier is an explicitly detached snapshot: arbitrary downstream
  maps cannot safely be retyped automatically when carrier cardinalities
  change. Supported live reconstruction and its safe fallback are described below.
- **Numerical evaluation:** `Workspace::evaluateScalar` and
  `evaluateCoordinateResult` return checked numerical results or structured
  failures (unsupported, outside domain/codomain, undefined, budget). All
  scalar and coordinate views, graph projections, probes and property samples
  consume these shared evaluations. A rejected diagnostic value is not a
  valid image; intermediate domain failures cannot be bypassed by composition.
  A floating sample does not certify rationality or totality. User-editable
  labels no longer determine whether a carrier is a numerical ribbon.
- **Presentation and history:** `MathPresentation.h` derives captions and
  decoration policy from model records; `MathHistory.h` observes mathematical
  edits with gesture coalescing and snapshots the model, not pane cameras or
  transient editing forms. `gui/MathViewState.h` holds independent pane state;
  `gui/MathDocument.h` provides a migration facade for the existing controller.
- **Atlas and scene lifecycle:** `MathAtlasDocument.h` turns plain card
  descriptors into model records without the atlas widget.
  `gui/MathSceneCodec.h` transforms a document and resolved proof into the
  existing scene JSON; `gui/MathSceneDemos.h` provides the eleven prepared
  records. Opening several scenes in a tab retains up to twelve previous or
  forward workspace snapshots (Restore previous/next workspace), including
  saved pins and view layout. This is separate from the graph Undo/Redo
  timeline and is intentionally not an automatic disk recovery system.

The `math_architecture` regression compiles the model/commands/atlas/history
without ImGui and exercises typed constructions, numerical failures,
transitive certificate invalidation and scene navigation. The existing UI
regressions exercise actual panes, including traversal of scene history.

### Typed carriers and live construction updates

`CarrierTypes.h` separates the mathematical carrier, operations, construction
definition and presentation storage. `Group` remains a compatibility façade
for old constructors and version-1 JSON. New code can use the typed
`Carrier` discriminant (finite indexed, numeric, free-word, symbolic-free,
presented-word and opaque carriers), `finiteCardinality()`, `numericCarrier()`,
and explicit interval factories. Finite cardinality is no longer inferred
from the abstract carrier's historical size sentinel. Optional
`domainRestrictions` persists open/closed bounds and excluded zero; older
v1 records are migrated from their original authored notation on import.
Interactive captions and renames never determine interval membership.
Numeric evaluation and presentation inspect the same typed restriction data.

A document map edit invokes `MathLiveConstruction.h` using the previous
recorded recipes and the actual edited graph. It computes the affected closure,
re-materializes supported exact finite products/coproducts and limits/colimits,
graph objects, checked universal mediators and compositions, and verifies the
whole candidate against the graph codec. Objects, canonical maps, and
reconstructible universal arrows retain IDs, positions and user names.
For instance changing a finite cospan can turn the same three-element pullback
into a four-element pullback. The matching projections and any still-compatible
checked mediators update rather than creating duplicate objects.

The transaction is deliberately conservative: unsupported symbolic
constructions, incompatible cones, user-edited canonical legs, or arbitrary
authored arrows on a re-enumerated carrier prevent replacing that affected
closure. The edited input remains, but old carriers and links remain as
explicit detached snapshots. There is no global transport rule for arbitrary
user maps. Pins on a changed enumeration are cleared, not reassigned to
unrelated values. Parameterized graph recipes update via the actual underlying
map, not by approximating the domain as a finite list.

Finite kernel/cokernel endpoints also refresh in place via
`MathEndpointRefresh.h` if their carrier and leg can safely be replaced.
When an attached map would be reinterpreted, a fresh current endpoint is
created beside the retained historical endpoint; its prior links and name
remain intact. Optional `historicalEnds` records in v1 document JSON preserve
this distinction. The property inspector describes that snapshot and the
last live construction update. These edits participate in document Undo/Redo.

The added `typed_carriers`, `math_live_construction` and
`math_endpoint_refresh` portable regressions exercise typed bounds and old
JSON migration, stable object and arrow identities, exact commuting maps,
unsafe fallback, element pin invalidation and scene roundtrips. The actual
property/scene UI regression checks the same three-to-four-tuple update,
undo/redo and retained user-attached endpoints.
