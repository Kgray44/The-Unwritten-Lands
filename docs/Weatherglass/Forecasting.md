# Forecasting from what the player knows

[Weatherglass](README.md) · [Atmosphere](Atmosphere.md) · [Build an observatory](../Ingenuity/Instrumentation/Observatory.md)

A sunny morning with high but falling pressure is an invitation to look west. It is possible to be right about the approaching front and wrong about which valley gets the rain. Preserve both outcomes.

## Separate the three records

| Record | Writer | Access |
| --- | --- | --- |
| Weather and water state | World authority and water owners | Drives physical consequences. Developers may inspect a labeled truth trace. |
| Observation | [Instrument](../Ingenuity/Instrumentation/Instruments.md) or an explicitly described basic local observation | Includes site, time, units, exposure, uncertainty and health. Available according to discovery, permissions and link state. |
| Forecast | Weatherglass estimator | Immutable issue using observations available at issue time, climate knowledge and a separate prediction model. Never reads future authority state, upcoming event schedule or its seed. |

Give everyone a plain-language local outlook based on the sky, recent conditions and regional climate. Identify it as an estimate. A field instrument adds a trace. A good upstream station adds lead time. A coastal network resolves the motion of a rain band. Twelve identical gauges under the same eave do not amount to twelve independent regions.

## A decision the player can make

> **Windward Valley · Autumn 24, noon**  
> Sunny, 22 °C. The barometer is still high at 1020 hPa, down 5 hPa since dawn. The wind has freshened. Rain is possible tonight. The western station has missed two reports.

The player can leave now, carry a receiver or wait for the next report. If the western link recovers, compare the pressure trend, moisture and cloud advance across both sites. An update might narrow the expected arrival to the evening. Keep the original note visible.

One possible test history follows. Feed only rows available at each issue time to the estimator.

| Time | °C | RH | Station hPa | Wind m/s | Visible conditions |
| --- | ---: | ---: | ---: | ---: | --- |
| 06:00 | 12 | 88% | 1025 | 0.8 | Mist along the shore |
| 09:00 | 17 | 65% | 1023 | 2.1 | Sunny |
| 12:00 | 22 | 52% | 1020 | 3.8 | Breezy and bright |
| 15:00 | 24 | 58% | 1016 | 6.2 | Clouds building |
| 18:00 | 21 | 76% | 1011 | 9.4 | Overcast |
| 21:00 | 18 | 93% | 1006 | 12.8 | Heavy rain |
| 00:00 | 15 | 96% | 1004 | 10.1 | Rain |
| 03:00 | 12 | 89% | 1008 | 7.2 | Showers |
| 06:00 next day | 10 | 81% | 1014 | 4.6 | Clearing |

Pair this with a second fixture with the same observations through noon. A drier track passes north, bringing a bright windy afternoon and no local rain. With identical estimator inputs and forecast seed, the noon outlook must be identical. Later observations may lead the forecasts apart. Also test heavy upstream rain with a dry downstream sky. A river warning can remain active after the rain outlook clears.

## From readings to outlook

1. **Take a time-bounded snapshot.** Include observations already received by the issue time, even if a later packet describes an earlier measurement. Apply authorization, sensor quality, age and station location as of capture. Exclude future arrivals, missing values, experimental overrides and unsourced estimates from measured history.
2. **Compare like with like.** Calculate pressure tendency in hPa over stated windows from one stable site. To compare elevations use a labeled common reference with uncertainty, or omit that comparison. A barometer carried up a mountain must not create a false front. Average wind components before converting to direction. Track gusts separately. Recover rain increments across counter resets by epoch.
3. **Estimate the present.** Combine regional climate with recent local trends and upstream reports. Account for elevation, wind exposure, motion, sensor bias, spatial correlation and missing coverage. A forest-floor reading is weak evidence of a calm mountain pass. Retain plausible alternative tracks when data is sparse.
4. **Project forward.** Start with inexpensive trend, persistence and seasonal baselines. Then compare a bounded ensemble of plausible initial conditions and front evolutions. Isolate the prediction clock and random stream. Cache by region, issue time, observation set and model revision. Redrawing the map or adding players cannot improve a forecast by rerolling it.
5. **Publish useful outcomes.** Give area, issue time, valid window, event definition, probability or a qualitative range, likely arrival, intensity range, coverage and reasoning. Distinguish chance of occurrence from confidence in the estimate. Use broad wording for sparse data. Mark an expired bulletin or changed world rules explicitly.
6. **Verify afterward.** Freeze each issue and compare to the event at its original site and time. Use authoritative outcomes for audit only. Record missing verification separately. Late telemetry can improve the next issue and historical charts without rewriting the old one.

### A probability the player can interpret

Define rain here as at least 0.2 mm at the homestead between 18:00 and 06:00. If 43 of 50 equally weighted scenarios meet it, the raw estimate is 86%. The journal can say **Rain likely overnight**. The detail page shows the threshold, sample size and limits. Avoid precise percentages until calibrated. A broad regional rain chance does not predict the fraction of time it will rain on a specific roof.

Offer separate outcomes for rain, intense rain, thunderstorms, exposed gusts, reduced visibility, frost, clearing and local flooding. The last requires the water owner's predicted stage and a named crossing threshold. Without those, report heavy upstream rainfall and uncertainty about the crossing. A forecast can trigger an advisory. Use a local measured interlock for protective machine actions.

## The weather journal

- **At a glance.** Tonight and tomorrow in everyday language, last update, arrows with their time windows, a reason to care and an optional suggestion such as “Shelter in the east cove before dusk.” No forced quests.
- **Field page.** Inked pressure trace, wind rose, cloud sketches, station marks and shaded areas of uncertainty. Differentiate measured, estimated and projected lines with shape and labels. Avoid revealing unknown terrain. Use text alternatives, selectable units, reduced motion and readable controller focus.
- **Observatory.** Overlay sites and timestamps, show stale intervals as gaps, inspect sensor height, calibration, missed packets and trend windows. Support analog chart rolls and a portable receiver using the same data.
- **Chronicle.** Daily extremes, seasonal means, rain totals, peak gust and site, first snow, dry spells, flood marks, wind roses and notable storms. Report coverage and distinguish observed records from simulated events. Attach private notes, authorized photographs and links to persistent damage. A table built from a storm-felled tree can retain the storm ID through a virtual stack.

Keep bounded high-rate rings, coarser time buckets and selected permanent events. Preserve count, valid duration, min, max, sum or integrated amount as appropriate, vector components and peak time. Never interpolate across travel, outages or an instrument move without marking the gap. A shared world does not imply shared private notes.

## Qualification

Test on withheld seeds, seasons and terrain. Separate development tuning from scoring. Compare against simple persistence and local climatology at matching lead times. For binary events report mean squared probability error, frequency by probability bin, counts, missed events and false alarms. For wind and temperature show absolute error, peak and arrival error. Compare local-only, useful upstream coverage, redundant stations and an outage. A good network should improve aggregate skill where observations are relevant. An individual forecast may still fail.

Keep raw cases where a likely storm missed. An estimator that wins by seeing future state, discarding bad predictions or changing the weather to fit its output fails even if its score is excellent.

## What the ridge station can tell you

Use a permissioned [Living Air observation](Living-Air/Consumers.md) with the mast height, terrain exposure, chart bearing and uncertainty. A report can suggest an updraft on the windward side. Retain the distinction between likely lift and measured climb. Withhold exact thermal centers, unvisited terrain and future event seeds. Verify that moving a mast into shelter changes subsequent local observations without revising yesterday’s issued outlook.
