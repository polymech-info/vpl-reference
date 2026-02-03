--This simple script shows how to use Maxscript to make a batch export
--of all tests files.
fn getFilesRecursive root pattern =
(
dir_array = GetDirectories (root+"/*")
for d in dir_array do
 join dir_array (GetDirectories (d+"/*"))

my_files = #()
for f in dir_array do
 join my_files (getFiles (f + pattern))

my_files
)

--get all .ms files and .max
msfiles =getFilesRecursive "../" "*.ms"
maxfiles =getFilesRecursive "../" "*.max"

for i = 1 to msfiles.count-1 do
(
	-- looking if this script is me
	isCallScript = findString msfiles[i] "16_Maxscript.ms" 

	-- Load each scene and execute its script
	-- do not launch the script + max if it is me
	if isCallScript == undefined then
	(
		loadMaxFile maxfiles[i] useFileUnits:true quiet:true
		fileIn msfiles[i] quiet:true
	)
)

