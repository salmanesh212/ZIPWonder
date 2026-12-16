# Identité Windows de ZipWonder (M8) : source unique pour la DLL du menu contextuel, le manifeste du
# paquet MSIX « sparse », le manifeste de ZipWonder.exe et le repli par le registre.
# Changer un CLSID ou l'identité oblige à désinstaller puis réinstaller le paquet.

# Un CLSID par entrée du menu contextuel (voir shell/windows/src/shell_logic.h).
set(ZW_CLSID_COMPRESS     "6EDF3D80-A26D-4A8B-A9FA-E232844C32DE")
set(ZW_CLSID_EXTRACT_HERE "400DC91F-0B5D-4A4B-B6C1-01C3D9F4B58D")
set(ZW_CLSID_EXTRACT_TO   "FB06391A-6C12-4C26-BA6E-8C69C4F0F6C5")
set(ZW_CLSID_OPEN         "A0C31E6A-8937-4070-862A-5A1B8A651F55")

# Identité du paquet. ZW_PACKAGE_PUBLISHER doit être EXACTEMENT le sujet du certificat de signature
# (ADR-0007 : certificat auto-signé pendant M8).
set(ZW_PACKAGE_NAME      "ZipWonder" CACHE STRING "Nom du paquet MSIX")
set(ZW_PACKAGE_PUBLISHER "CN=Mohamed Salmane SHAME" CACHE STRING "Sujet du certificat qui signe le paquet")
set(ZW_PACKAGE_PUBLISHER_DISPLAY "Mohamed Salmane SHAME")
set(ZW_APPLICATION_ID    "ZipWonder")
