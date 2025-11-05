#!/usr/bin/env python
import plotly
import pandas
import numpy
import xml.etree.ElementTree
import argparse
import ntpath

argparser = argparse.ArgumentParser(description = "Plots PasTRM results.")
argparser.add_argument("results_file", metavar = "results_file", type = str, help = "XML file with PasTRM results.")
args = argparser.parse_args()
results_path = ntpath.dirname(args.results_file)

tree = xml.etree.ElementTree.parse(args.results_file)
trans = tree.getroot().find("{DHI.PASTRM}TransportModule")
grid = trans.find("{DHI.PASTRM}GridSize")
n_rows = int(grid.find("{DHI.PASTRM}Nrows").text)
n_cols = int(grid.find("{DHI.PASTRM}Ncols").text)
time_steps = trans.findall("{DHI.PASTRM}TransportComponents")

sliders = {}
layout = []
frames = {}
min_z = {}
max_z = {}
comp_names = []
for ts in time_steps:
    time = ts.attrib["Time"]
    trans_comps = ts.findall("{DHI.PASTRM}Component")
    for comp in trans_comps:
        comp_name = comp.attrib["name"]
        if not comp_name in comp_names:
            comp_names.append(comp_name)
            min_z[comp_name] = 1e4
            max_z[comp_name] = -1e4
            sliders[comp_name] = { 'len': 0.9, 'x': 0.1, 'y': 0, 'steps': [] }
            frames[comp_name] = []

        csv_file = comp.find("{DHI.PASTRM}FileCSV").text
        z_data = pandas.read_csv(ntpath.join(results_path, csv_file), header = None)
        z_data = z_data.as_matrix()
        z_data = z_data.reshape((n_rows, n_cols))
        if n_cols == 1: # duplicate data to be visible
            z_data = numpy.insert(z_data, 0, z_data[:,0], axis=1)

        curr_min = numpy.amin(z_data)
        if curr_min < min_z[comp_name]:
            min_z[comp_name] = curr_min
        curr_max = numpy.amax(z_data)
        if curr_max > max_z[comp_name]:
            max_z[comp_name] = curr_max

        slider_step = {'args': [[time], {'frame': {'duration': 300, 'redraw': False}, 'mode': 'immediate', 'transition': {'duration': 300}}],
            'label': time, 'method': 'animate'}
        sliders[comp_name]['steps'].append(slider_step)
        frames[comp_name].append({"name": time, 'data': [plotly.graph_objs.Surface(z = z_data)], "layout":
            plotly.graph_objs.Layout(title = "PasTRM results for component " + comp_name + ", time step " + time) })

for comp_name in comp_names:
    layout = plotly.graph_objs.Layout(
        title = "PasTRM results", autosize = True, sliders = [sliders[comp_name]],
        scene = dict(zaxis = dict(range = [min_z[comp_name], max_z[comp_name]],)))
    fig = plotly.graph_objs.Figure(data = frames[comp_name][0]["data"], layout = layout, frames = frames[comp_name])
    plotly.offline.plot(fig, filename = "pastrm_results_" + comp_name + ".html", auto_open = False)
