Folder for certain files which are internal to fig
For example, the mesh and material used for certain colliders will be in here

The assets to be loaded on startup should be defined in a file called assets.txt (temporary format for now),
and follows a comma and new line separated format. Each asset to be loaded needs a name, a category, and a path. 
The path is relative to this file. Example:

This is a name for a material,MATERIAL,materials/material.fmat
This is a name for a mesh,MESH,meshes/mesh.obj
