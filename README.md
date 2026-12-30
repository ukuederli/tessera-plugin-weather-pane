# Weather pane

The weather as a picture, and beside it the temperature, the humidity, the pressure and the wind speed.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **Weather pane** tile from the library's Plugins group.
3. Choose a **weather entity** of Home Assistant. It gives the picture and all four values.

To show your own sensors, fill in any of these. An empty one keeps the value of the weather entity.

| Setting | What it does |
|---|---|
| Own temperature, humidity, pressure and wind sensor | Replaces that one value. **Fill from a device** fills them all from one weather station. |
| Wind speed in | m/s, km/h, mph or knots. Otherwise the unit Home Assistant gives. |
| Sun | After sunset the picture shows the moon instead of the sun. |

## Good to know

- A sensor of your own that has no value shows as `-`. The tile does not fall back to the weather entity, so you see
  that the sensor is away.
- The pictures take about 370 KB of flash. A screen without memory for pictures (the CYD) leaves them out and shows
  Tessera's own icons.

## Tested on

Used on a Guition 4-inch (480 x 480). On the CYD 2.8-inch and the Guition 10.1-inch it was checked in Tessera's preview
bench, not on a real screen.

## Licence

The code is under the MIT licence.

The weather icons were made new for this project by Urs P. Küderli and use no other icon set.
They are waived under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/): free for any use, no permission and no credit needed.

## Problems

Open an issue in this repository, with your screen model and the plugin's version.
