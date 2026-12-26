#pragma once

#include "math/orbit.h"
#include "math/quantity.h"

namespace astro::presets::orbits
{
    /** JPL Horizons, JD 2451545.0 TDB, J2000 ecliptic. Distances in km and angles in degrees. */
    namespace detail
    {
        constexpr math::orbit::orbital_elements<double, length_input> elements(
            double axis, double eccentricity, double tilt, double node, double periapsis,
            double anomaly)
        {
            using numeric::degrees_to_radians;
            return {
                .semi_major_axis = kilometers(axis),
                .eccentricity = eccentricity,
                .inclination = degrees_to_radians(tilt),
                .longitude_of_ascending_node = degrees_to_radians(node),
                .argument_of_periapsis = degrees_to_radians(periapsis),
                .true_anomaly = degrees_to_radians(anomaly)
            };
        }
    }

    /* Planetary system barycenters and dwarf planets relative to the Sun. */
    inline constexpr auto mercury = detail::elements(
        57909068.29453, 0.2056302933706, 7.005014303275,
        48.33053855198, 29.12428165738, 176.4950862747);
    inline constexpr auto venus = detail::elements(
        108208168.1709, 0.006755786251886, 3.394589649081,
        76.67837411647, 55.1859670294, 50.7120282396);
    inline constexpr auto earth = detail::elements(
        149597336.2233, 0.01670236222428, 0.0001034624342994,
        140.2921798842, 322.6257524989, 357.4614823165);
    inline constexpr auto mars = detail::elements(
        227939132.8782, 0.09331510156051, 1.849876455663,
        49.56200645403, 286.5373814059, 23.33319752933);
    inline constexpr auto jupiter = detail::elements(
        778547206.5113, 0.04877487762533, 1.304625372772,
        100.4916213526, 275.0660120162, 20.73114435872);
    inline constexpr auto saturn = detail::elements(
        1433449366.277, 0.05572339465749, 2.485250440984,
        113.6429621252, 336.0136248889, 316.0468724359);
    inline constexpr auto uranus = detail::elements(
        2876679778.878, 0.04440552558428, 0.7725675263741,
        73.98941630129, 96.54166904617, 145.8896911494);
    inline constexpr auto neptune = detail::elements(
        4503440391.917, 0.01121514293584, 1.767986348574,
        131.7938660577, 265.6489453998, 266.4823502282);
    inline constexpr auto pluto = detail::elements(
        5873861272.098, 0.2446745123196, 17.15136439626,
        110.2869297418, 113.7629024885, 25.21019035239);
    inline constexpr auto ceres = detail::elements(
        413861913.8912, 0.07837562647163, 10.58336045806,
        80.49435747295, 73.92286274285, 7.246681675033);
    inline constexpr auto haumea = detail::elements(
        6419133579.383, 0.1999209495775, 28.20614176692,
        121.9332385932, 240.5907776702, 186.5367939018);
    inline constexpr auto makemake = detail::elements(
        6787563233.624, 0.1645232903299, 29.0001855392,
        79.27490607393, 296.2809991935, 150.1919056358);
    inline constexpr auto eris = detail::elements(
        10193579260.17, 0.4325050983099, 43.74050564207,
        36.12852074097, 150.844809645, 186.2980795979);

    /* Satellite orbits relative to their planet. */
    inline constexpr auto moon = detail::elements(
        381874.52485, 0.06314721685094, 5.240273000309,
        123.9580554372, 308.9226727207, 150.3997599894);

    inline constexpr auto phobos = detail::elements(
        9378.610328445, 0.0146984185197, 26.05670195884,
        84.81514244057, 342.7848642391, 189.5402120475);
    inline constexpr auto deimos = detail::elements(
        23458.18251161, 0.0003299624878237, 27.56936980387,
        83.66926662588, 211.8947925262, 5.097309391845);

    inline constexpr auto io = detail::elements(
        422036.4314845, 0.004715688921346, 2.212617763556,
        336.8524452086, 66.16488500283, 334.9249229709);
    inline constexpr auto europa = detail::elements(
        671248.4976902, 0.009812823575576, 1.790971209716,
        332.6287323572, 254.6471423731, 345.1244030998);
    inline constexpr auto ganymede = detail::elements(
        1070497.481019, 0.001457215292672, 2.214148041848,
        343.1728455275, 319.8078127226, 276.8830091131);
    inline constexpr auto callisto = detail::elements(
        1882772.953875, 0.007439434600948, 2.016916220859,
        337.9426103461, 16.12689497888, 85.96893475256);

    inline constexpr auto mimas = detail::elements(
        186036.8223904, 0.02175634846415, 27.00265761372,
        172.0569449519, 108.725383806, 38.94545277798);
    inline constexpr auto enceladus = detail::elements(
        238419.8688441, 0.006351597350212, 28.05202310549,
        169.5065956329, 135.4830251985, 7.042211873798);
    inline constexpr auto tethys = detail::elements(
        294980.2530853, 0.0009698778768677, 27.22072909012,
        167.9977256764, 158.0570744865, 350.3642295216);
    inline constexpr auto dione = detail::elements(
        377652.1784819, 0.002928360145097, 28.04139510566,
        169.4701967861, 164.9353995421, 331.8988072472);
    inline constexpr auto rhea = detail::elements(
        527225.2527316, 0.0008002149724315, 28.24141737577,
        168.9842022221, 165.7818213737, 206.8606579601);
    inline constexpr auto titan = detail::elements(
        1221934.800913, 0.02860066256433, 27.71833887311,
        169.2391602866, 164.4091285734, 164.3394941109);
    inline constexpr auto iapetus = detail::elements(
        3562566.556812, 0.02786249162023, 17.23820439459,
        139.6917551277, 229.6583954051, 206.5627401083);

    inline constexpr auto miranda = detail::elements(
        129871.7551017, 0.001509798566639, 97.25415391961,
        172.0875833033, 261.0221270815, 62.21487284322);
    inline constexpr auto ariel = detail::elements(
        190941.3469792, 0.001520812328869, 97.71931922807,
        167.6455486423, 45.35674156752, 152.8739084559);
    inline constexpr auto umbriel = detail::elements(
        266012.1887487, 0.004170165145635, 97.66606723745,
        167.6381821496, 334.9516684491, 270.745574516);
    inline constexpr auto titania = detail::elements(
        436292.6755952, 0.002479000317147, 97.81836838381,
        167.6178145946, 202.1167721066, 74.69063282764);
    inline constexpr auto oberon = detail::elements(
        583549.944051, 0.00055232448474, 97.87585296036,
        167.7555265636, 254.0067252061, 93.55946219273);

    inline constexpr auto triton = detail::elements(
        354766.0619253, 0.0001461079095879, 130.2614060073,
        215.8591103702, 91.171381194, 343.4559041664);
    inline constexpr auto nereid = detail::elements(
        5511154.829107, 0.7506509374057, 5.060553241702,
        319.5912156887, 297.0020523243, 187.8226888377);

    inline constexpr auto charon = detail::elements(
        19595.76204124, 0.0001610672790945, 112.8908097641,
        227.3916867009, 172.5855027165, 148.674731166);
    inline constexpr auto styx = detail::elements(
        42207.15400975, 0.1008358017601, 112.8649522054,
        227.3421848362, 296.2783866945, 274.4117073271);
    inline constexpr auto nix = detail::elements(
        39325.74461676, 0.2041774417403, 112.8884455819,
        227.4192594992, 304.7898607161, 162.82724657);
    inline constexpr auto kerberos = detail::elements(
        133083.7395697, 0.5554927391018, 113.2384936738,
        227.2405118262, 298.7206248376, 347.4010050101);
    inline constexpr auto hydra = detail::elements(
        98706.39573541, 0.3668688814493, 112.6866908441,
        227.5672895687, 283.3207225636, 328.3372219384);
}
