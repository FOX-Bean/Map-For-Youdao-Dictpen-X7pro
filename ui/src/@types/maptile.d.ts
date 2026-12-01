declare module 'editor' {
    export class Shell {
        static exec(cmd: string): Promise<string>;
    }
    export class MapTile {
        static downloadTile(url: string, key: string): Promise<string>;
        static tilePath(key: string): Promise<string>;
        static tileDataUrl(key: string): Promise<string>;
        static downloadTileAsDataUrl(url: string, key: string): Promise<string>;
        static downloadBatch(reqText: string): Promise<string>;
        static locateByIp(): Promise<string>;
        static searchPlace(query: string): Promise<string>;
        static clearCache(): Promise<string>;
        static cacheCount(): Promise<string>;
    }
}