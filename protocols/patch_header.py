#!/usr/bin/env python3
import sys

with open(sys.argv[1]) as f:
    contents = f.read()

contents = contents.replace(", namespace", ", layer_namespace")
contents = contents.replace("*namespace", "*layer_namespace")

with open(sys.argv[2], 'w') as f:
    
    f.write(contents)
