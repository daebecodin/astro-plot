/** @file
 * Save one figure with every backend of the package.
 */
#include "plots/plotly.h"
#ifdef WITH_IMPLOT
#include "plots/implot.h"
#endif

int main()
{
    const double time[]{0, 1, 2}, energy[]{4, 5, 3};
    const auto fig = plots::figure::xy().line("Energy", time, energy);
    plots::plotly::save(fig, {.file = "energy.html"});
#ifdef WITH_IMPLOT
    plots::implot::save(fig, {.file = "energy"});
#endif
}
