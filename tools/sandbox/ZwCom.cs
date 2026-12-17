// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
//
// Appelle les entrées du menu de ZipWonder exactement comme l'Explorateur : activation COM par CLSID
// (le catalogue du paquet, ou le registre pour l'ancien menu), puis IExplorerCommand.
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;

[ComImport, Guid("b63ea76d-1f85-456f-a19c-48159efa858b"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
public interface IShellItemArray { }

[ComImport, Guid("a08ce4d0-fa25-44ab-b57c-c7b1c323e0b9"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
public interface IExplorerCommand {
    [PreserveSig] int GetTitle(IShellItemArray items, [MarshalAs(UnmanagedType.LPWStr)] out string name);
    [PreserveSig] int GetIcon(IShellItemArray items, [MarshalAs(UnmanagedType.LPWStr)] out string icon);
    [PreserveSig] int GetToolTip(IShellItemArray items, [MarshalAs(UnmanagedType.LPWStr)] out string tip);
    [PreserveSig] int GetCanonicalName(out Guid name);
    [PreserveSig] int GetState(IShellItemArray items, [MarshalAs(UnmanagedType.Bool)] bool okToBeSlow, out uint state);
    [PreserveSig] int Invoke(IShellItemArray items, IntPtr bindCtx);
    [PreserveSig] int GetFlags(out uint flags);
    [PreserveSig] int EnumSubCommands(out IntPtr enumerator);
}

public static class ZwCom {
    [DllImport("shell32.dll", CharSet = CharSet.Unicode)] static extern IntPtr ILCreateFromPathW(string path);
    [DllImport("shell32.dll")] static extern void ILFree(IntPtr pidl);
    [DllImport("shell32.dll")] static extern int SHCreateShellItemArrayFromIDLists(uint count, IntPtr[] pidls, out IShellItemArray items);

    public static IShellItemArray Items(string[] paths) {
        var pidls = new List<IntPtr>();
        foreach (var p in paths) {
            var pidl = ILCreateFromPathW(p);
            if (pidl == IntPtr.Zero) throw new ArgumentException("Chemin introuvable : " + p);
            pidls.Add(pidl);
        }
        IShellItemArray items;
        int hr = SHCreateShellItemArrayFromIDLists((uint)pidls.Count, pidls.ToArray(), out items);
        foreach (var p in pidls) ILFree(p);
        Marshal.ThrowExceptionForHR(hr);
        return items;
    }

    public static IExplorerCommand Create(string clsid) {
        var type = Type.GetTypeFromCLSID(new Guid(clsid), true);
        return (IExplorerCommand)Activator.CreateInstance(type);
    }

    // Renvoie "visible|titre" ou "caché".
    public static string Describe(string clsid, string[] paths) {
        var cmd = Create(clsid);
        var items = Items(paths);
        uint state;
        Marshal.ThrowExceptionForHR(cmd.GetState(items, false, out state));
        if (state != 0) return "caché";
        string title;
        Marshal.ThrowExceptionForHR(cmd.GetTitle(items, out title));
        return "visible|" + title;
    }

    public static int Invoke(string clsid, string[] paths) {
        return Create(clsid).Invoke(Items(paths), IntPtr.Zero);
    }
}
