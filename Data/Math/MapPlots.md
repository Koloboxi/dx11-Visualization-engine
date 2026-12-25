# Map projections

The **Map ribbons** pane provides three projection modes:
- **Bands**: the existing editable ribbons, their numeric range/sequence views,
  and free-group/module charts.
- **Plot**: a Cartesian graph of the selected computable map. In **Whole diagram**,
  place independent graph cards near the corresponding arrows, without moving
  the objects; the plotted arrow's ordinary beam bundle is suppressed unless
  a traced element is highlighted. Its source and target remain connected.
- **Hybrid**: retain the ordinary ribbons and add a focused graph card nearby.
  In crowded diagrams, cards are omitted rather than hide other objects.

Plot range controls the displayed input interval, optional output scale,
coordinate pair and other input coordinates. R→R uses a sampled curve with
gaps at undefined probes and detected jumps. No sampling algorithm can certify
continuity or find all singularities. For N and Z, points are sampled only at
admissible integer inputs. Q uses rational-grid samples. Finite maps use actual
element indices (hover displays element labels) and coordinate plots use the
supported integer-coordinate evaluation of the workspace, not a fictional
continuous extension. For a multidimensional map, choose an input/output
coordinate and fix the other input coordinates, or sample a second coordinate
with a color-coded point cloud. Formal arrows with no evaluator have no plot.
Hover a plotted point to inspect the actual input/output; if that input also
occurs on a visible source ribbon, the existing image/preimage trace is reused.
Click a graph card to select its map. Modes/ranges are stored in scene view
settings. Bands remains the default, so old saved views work unchanged.

Each plot has its own numerical viewport: the mouse wheel zooms about the
pointer inside that plot, and a middle-mouse drag pans its x/y limits. The
samples, graduations and clipping update as the viewport changes; in Whole
and Hybrid this does not change the surrounding canvas or another plot card.
Finite element indices and natural-number inputs stay within their domain.
Fit resets an isolated Plot's range; Fit in Whole/Hybrid resets the canvas.
The Plot range menu can reset the selected graph independently.
