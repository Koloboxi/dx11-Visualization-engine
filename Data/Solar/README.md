# Offline data

- earth.jpg is earth_atmos_2048.jpg from the three.js example textures.
  https://github.com/mrdoob/three.js/tree/dev/examples/textures/planets
  See three-LICENSE.txt.
- stars.tsv is derived from stars.6.json in Olaf Frohn's D3-Celestial.
  https://github.com/ofrohn/d3-celestial/blob/master/data/stars.6.json
  See stars-LICENSE.txt. Columns are HIP, right ascension in degrees,
  declination in degrees, visual magnitude and B-V colour index.
- moons.tsv contains JPL mean elements and radii extracted from
  https://ssd.jpl.nasa.gov/sats/elem/ and https://ssd.jpl.nasa.gov/sats/phys_par/.
  Columns are host, name, JPL ID, radius (km, 0 if unavailable), reference
  frame, epoch (TDB days from J2000), semimajor axis (km), eccentricity,
  argument of periapsis, mean anomaly, inclination, node, sidereal period
  (days), Laplace pole RA and declination. Angles are in degrees.
  The first entry is the Moon. The last two columns apply to Laplace
  frames only. Catalogue rows for the Moon and Galilean moons supply
  metadata while Astronomy Engine provides their positions.
- Globe.hlsl is compiled locally by the DX11 renderer at scene startup.
